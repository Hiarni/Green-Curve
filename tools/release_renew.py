# SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
# SPDX-License-Identifier: MIT
"""Renew ONLY the signed freshness envelope of the latest published release.

Copies up to 0.35.0 refuse update metadata older than 30 days, so while such a
copy should still find the latest release its `greencurve-update-v2.txt`/`.sig`
must be re-signed before then.  Later copies accept it without a limit
(source/update_freshness_policy.h).  This is the automated form of the
renewal runbook, with the same gates as initial publication:

1. The GitHub tag resolves to the reviewed commit, and the release is the
   current `releases/latest` (renewing anything else changes nothing clients
   fetch).
2. The PUBLISHED v1 manifest's signature verifies against one of the
   embedded keys, and it names exactly the published installers by size and SHA-256,
   both of which carry release-workflow provenance for that commit.
3. A new envelope is signed over those EXACT v1 bytes; the v1 pair and the
   installers are never regenerated or uploaded.
4. After an explicit (non-dry-run) invocation, only the v2 pair is replaced,
   then fetched anonymously and checked byte for byte and for expiry.
"""

import json
import re
import shutil
import sys
import tempfile
import time
from pathlib import Path

import release_post
import update_freshness
import update_manifest_tools
import update_public_keys

V1_MANIFEST = "greencurve-update-manifest.txt"
V1_SIGNATURE = "greencurve-update-manifest.sig"


def _manifest_entries(payload):
    return update_manifest_tools.parse_manifest(payload)


def _verify_signature(root, manifest, signature, pubkey_hex=None):
    """Against the given key, or like a client against every accepted one."""
    keys = ["--pubkey", pubkey_hex] if pubkey_hex else update_public_keys.verify_arguments(root)
    release_post.run_command([sys.executable, str(root / "tools" / "update_signing.py"),
                              "verify", str(manifest), "--sig", str(signature), *keys])


def _check_published_installers(entries, version, directory):
    """The signed v1 manifest must name the published installers exactly."""
    if entries.get("format") != "1" or entries.get("version") != version:
        raise ValueError("published manifest does not describe this version")
    installers = []
    for arch in release_post.INSTALLER_ARCHES:
        expected_name = f"greencurve-{version}-windows-{arch}-setup.exe"
        if entries.get(f"{arch}_file") != expected_name:
            raise ValueError(f"published manifest does not name {expected_name}")
        path = directory / expected_name
        if not path.is_file():
            raise FileNotFoundError(f"missing published installer: {expected_name}")
        size = entries.get(f"{arch}_size", "")
        digest = entries.get(f"{arch}_sha256", "").lower()
        if not size.isdigit() or path.stat().st_size != int(size):
            raise ValueError(f"{expected_name} size differs from the signed manifest")
        if release_post.sha256_file(path) != digest:
            raise ValueError(f"{expected_name} SHA-256 differs from the signed manifest")
        installers.append(path)
    return installers


def _upload_pair(repo, version, pair):
    release_post.run_command(["gh", "release", "upload", version, "--repo", repo,
                              *(str(path) for path in pair), "--clobber"])


def _download_published_pair(repo, version, work, info):
    """The v2 pair clients fetch right now, or None when it is not complete."""
    names = (update_freshness.MANIFEST_ASSET, update_freshness.SIGNATURE_ASSET)
    if not set(names) <= {asset["name"] for asset in info.get("assets", [])}:
        return None
    directory = work / "previous"
    directory.mkdir()
    release_post.run_command(["gh", "release", "download", version, "--repo", repo,
                              "--pattern", names[0], "--pattern", names[1],
                              "--dir", str(directory)])
    pair = tuple(directory / name for name in names)
    return pair if all(path.is_file() for path in pair) else None


def _restore_published_pair(repo, version, previous):
    advice = "Run the renewal again; until then clients may reject the update metadata."
    if not previous:
        print(f"WARNING: no complete earlier pair to put back. {advice}")
        return
    try:
        _upload_pair(repo, version, previous)
        print("The previously published pair was put back; clients keep using it.")
    except Exception as error:  # noqa: BLE001 - the upload error is reported too
        print(f"WARNING: could not put the earlier pair back ({error}). {advice}")


def replace_pair(repo, version, previous, pair):
    """Replace the v2 pair; whatever stops the upload, the old pair goes back."""
    try:
        _upload_pair(repo, version, pair)
    except BaseException as error:  # noqa: BLE001 - Ctrl+C leaves half a pair too
        print("The upload stopped; putting the earlier pair back. "
              "If that is interrupted as well, run this again.")
        _restore_published_pair(repo, version, previous)
        if not isinstance(error, Exception):
            raise
        raise RuntimeError(f"freshness upload failed: {error}") from error


def publish_metadata(repo, version, work, info, v1_pair, v2_pair):
    """First publication, also after one that stopped half way.

    The v1 pair is deterministic, so a published file must equal ours and is
    left alone.  The v2 pair carries a new time and is replaced as a pair."""
    names = {asset["name"] for asset in info.get("assets", [])}
    if not names & {path.name for path in (*v1_pair, *v2_pair)}:
        release_post.run_command(["gh", "release", "upload", version, "--repo", repo,
                                  *(str(path) for path in (*v1_pair, *v2_pair))])
        return
    print("Some update metadata is already published; completing it...")
    present = [path for path in v1_pair if path.name in names]
    if present:
        directory = work / "published-v1"
        directory.mkdir()
        patterns = [part for path in present for part in ("--pattern", path.name)]
        release_post.run_command(["gh", "release", "download", version, "--repo", repo,
                                  *patterns, "--dir", str(directory)])
        for path in present:
            if (directory / path.name).read_bytes() != path.read_bytes():
                raise ValueError(f"the published {path.name} differs from the one signed now")
    missing = [str(path) for path in v1_pair if path.name not in names]
    if missing:
        release_post.run_command(["gh", "release", "upload", version, "--repo", repo, *missing])
    replace_pair(repo, version, _download_published_pair(repo, version, work, info), v2_pair)


def run_renew_freshness(repo, version, key_path, root_dir, dry_run=False,
                        source_commit=None, now=None, signing_slot="active"):
    root = Path(root_dir)
    update_manifest_tools.validate_version(version)
    if not re.fullmatch(r"[A-Za-z0-9_-]+/[A-Za-z0-9_.-]+", repo):
        raise ValueError("release repository must have owner/repo form")
    print(f"=== Freshness renewal for {version} on {repo} ===")

    expected_commit = release_post.reviewed_release_commit(root, version, source_commit)
    published_commit = release_post.remote_release_commit(repo, version)
    if published_commit != expected_commit:
        raise ValueError(f"release source commit mismatch: reviewed {expected_commit}, "
                         f"GitHub tag {published_commit}")

    release_post.require_latest_release(repo, version)

    info = json.loads(release_post.run_command(
        ["gh", "release", "view", version, "--repo", repo, "--json", "isDraft,isPrerelease,assets"]))
    if info.get("isDraft") or info.get("isPrerelease"):
        raise ValueError(f"release {version} is a draft or pre-release")
    installer_names = [f"greencurve-{version}-windows-{arch}-setup.exe"
                       for arch in release_post.INSTALLER_ARCHES]
    required = {V1_MANIFEST, V1_SIGNATURE, *installer_names}
    missing = required - {asset["name"] for asset in info.get("assets", [])}
    if missing:
        raise ValueError("release is missing assets needed for renewal: " + ", ".join(sorted(missing)))

    pubkey_hex = update_public_keys.key_hex(root, signing_slot)
    key_file = Path(key_path) if key_path else update_public_keys.default_key_path(signing_slot)
    if not key_file or not key_file.exists():
        raise FileNotFoundError(f"update signing key not found: {key_file}")

    temp_dir = tempfile.mkdtemp(prefix=f"greencurve-{version}-renew-")
    try:
        work = Path(temp_dir)
        download = ["gh", "release", "download", version, "--repo", repo,
                    "--pattern", V1_MANIFEST, "--pattern", V1_SIGNATURE]
        for name in installer_names:
            download.extend(["--pattern", name])
        release_post.run_command(download + ["--dir", str(work)])

        v1_manifest, v1_signature = work / V1_MANIFEST, work / V1_SIGNATURE
        if not v1_manifest.is_file() or not v1_signature.is_file():
            raise FileNotFoundError("published v1 manifest or signature did not download")
        print("Verifying the published v1 manifest signature...")
        _verify_signature(root, v1_manifest, v1_signature)
        v1_bytes = v1_manifest.read_bytes()
        installers = _check_published_installers(_manifest_entries(v1_bytes), version, work)
        print("Verifying both installers' provenance before using the key...")
        for installer in installers:
            release_post.verify_installer_provenance(installer, repo, expected_commit)

        release_post.require_latest_release(repo, version)
        release_post.require_correct_clock(now)
        print("Signing a new freshness envelope over the unchanged v1 bytes...")
        release_post.run_command([sys.executable, str(root / "tools" / "update_signing.py"),
                                  "renew-freshness", str(v1_manifest),
                                  "--key", str(key_file), "--dir", str(work)])
        fresh_manifest = work / update_freshness.MANIFEST_ASSET
        fresh_signature = work / update_freshness.SIGNATURE_ASSET
        if v1_manifest.read_bytes() != v1_bytes:
            raise ValueError("renewal modified the v1 manifest")
        if update_freshness.unwrap(fresh_manifest.read_bytes(), now) != v1_bytes:
            raise ValueError("renewed envelope does not carry the exact published v1 manifest")
        _verify_signature(root, fresh_manifest, fresh_signature, pubkey_hex)
        expires = int(re.search(rb"expires=([0-9]+)\n", fresh_manifest.read_bytes()).group(1))
        expiry_text = time.strftime("%Y-%m-%d %H:%M UTC", time.gmtime(expires))
        if dry_run:
            print(f"\n[DRY-RUN] Renewed envelope verified (would expire {expiry_text}). "
                  "Nothing was uploaded.")
            return True

        # GitHub replaces assets one at a time, so an interrupted upload can
        # leave a new manifest beside the old signature, which every client
        # rejects.  Keep the published pair at hand to put it back.
        previous = _download_published_pair(repo, version, work, info)
        release_post.require_latest_release(repo, version)
        print("Replacing ONLY the v2 freshness pair on the release...")
        replace_pair(repo, version, previous, (fresh_manifest, fresh_signature))

        print("Verifying anonymous delivery from releases/latest/download...")
        verify_dir = work / "verify"
        verify_dir.mkdir()
        base = f"https://github.com/{repo}/releases/latest/download"
        for local in (fresh_manifest, fresh_signature):
            network, _ = release_post.fetch_url(f"{base}/{local.name}", verify_dir / local.name)
            if network != local.read_bytes():
                raise ValueError("published freshness bytes differ from the renewed envelope")
        if update_freshness.unwrap((verify_dir / fresh_manifest.name).read_bytes(), now) != v1_bytes:
            raise ValueError("delivered envelope does not carry the published v1 manifest")
        _verify_signature(root, verify_dir / fresh_manifest.name,
                          verify_dir / fresh_signature.name, pubkey_hex)
        network_v1, _ = release_post.fetch_url(f"{base}/{V1_MANIFEST}", verify_dir / V1_MANIFEST)
        if network_v1 != v1_bytes:
            raise ValueError("the delivered v1 manifest changed during renewal")
        print(f"\nSUCCESS: {version} freshness renewed; it now expires {expiry_text}. "
              "Renew again before then.")
        return True
    finally:
        shutil.rmtree(temp_dir, ignore_errors=True)
