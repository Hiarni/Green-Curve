<div align="center">

<img src="https://cdn.jsdelivr.net/gh/twitter/twemoji@14.0.2/assets/svg/1f1e9-1f1ea.svg" width="18" alt="DE"> <a href="README.md">Deutsch</a> &nbsp;·&nbsp; <img src="https://cdn.jsdelivr.net/gh/twitter/twemoji@14.0.2/assets/svg/1f1ec-1f1e7.svg" width="18" alt="GB"> <b>English</b>

<img src="packaging/arch/greencurve.png" width="112" alt="Green Curve">

# Green Curve

**Tune the voltage/frequency curve of NVIDIA graphics cards live, on Windows and Linux.**

VF-curve editing · clock, memory and power limit · fan curves · 5 profiles with hotkeys · automatic profile switching per app

![Version](https://img.shields.io/github/v/release/Hiarni/Green-Curve?label=Version&color=5b6cff)
![Windows](https://img.shields.io/badge/Windows-x64-0078d4?logo=windows&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-x64-fcc624?logo=linux&logoColor=black)
![C++](https://img.shields.io/badge/C%2B%2B-Win32_%7C_TUI-00599c?logo=cplusplus&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-f5a623)

[**Download**](../../releases/latest) · [**All versions**](../../releases) · [**Changelog**](CHANGELOG.en.md)

<sub>GeForce cards from Pascal to Blackwell · Windows x64 and Linux x64 · needs the NVIDIA driver · interface in English and German</sub>

</div>

<img width="883" alt="Green Curve on Windows: curve, live sensors, points and profiles" src="docs/windows-main-en.png">

<details>
<summary>More windows on Windows: fan curve, more clock domains, automatic profile switching, profile name, updates</summary>

<img width="420" alt="Custom fan curve" src="docs/windows-fan-en.png">
<img width="440" alt="More clock domains XBAR, SYS and VIDEO" src="docs/windows-advanced-en.png">
<img width="560" alt="Rules and hotkeys for automatic profile switching" src="docs/windows-auto-profiles-en.png">
<img width="360" alt="Name a profile" src="docs/windows-profile-name-en.png">
<img width="400" alt="Updates window" src="docs/windows-updates-en.png">

</details>

<details>
<summary>Linux terminal interface (works with the mouse too)</summary>

<img width="883" alt="VF CURVE tab in the terminal" src="docs/linux-vf-en.png">
<img width="883" alt="FAN CURVE tab in the terminal" src="docs/linux-fan-en.png">
<img width="883" alt="PROFILES tab in the terminal" src="docs/linux-profiles-en.png">
<img width="883" alt="ADVANCED tab in the terminal" src="docs/linux-advanced-en.png">

</details>

<sub>All pictures show sample data, not a recommendation for a real card.</sub>

## Quick start

1. **Windows:** run `greencurve-<version>-windows-x64-setup.exe`. **Linux:** install the package for your distribution, or extract the `.tar.xz` and run `sudo ./greencurve-setup.sh install`.
2. Before tuning a new card, driver or architecture for the first time, run the self-test. It changes nothing:
   `greencurve.exe --self-test` (Windows, as administrator) or `greencurve --self-test` (Linux).
3. Start Green Curve, set the curve, clocks or fans, press **Apply Changes** and save it to a profile.

> Green Curve changes clocks, voltage, power limit and fans. This can cause instability or damage hardware. Keep an eye on temperatures and stability, see [Safety warning](#safety-warning).

## Features

| Area | What it does |
|---|---|
| **VF curve** | View the live curve and change single points, in a native window on Windows and in the terminal on Linux |
| **Curve with the mouse** | On Windows the pointer shows the values at a point, a click jumps to the table, dragging changes the clock. A thin line shows the card's default |
| **Undo** | On Windows a button and `Ctrl+Z` take back any input that has not been applied yet |
| **Point locks** | Click 1: flatten the curve from that point on · click 2: pin the clock (via NVML) · click 3: release; right-click picks directly |
| **Lock guidance** | Shows at the lock checkbox and on Apply which clocks work there and offers a fitting value, see [Locking points](#locking-points) |
| **Live sensors** | Clocks, temperature, power, fan and estimated core voltage stay visible while tuning; can be turned off |
| **Small history** | On Windows the corner of the chart shows temperature, clock and power of the last five minutes |
| **Clocks and power** | GPU core and memory clock offset, power limit from 50 to 150% (as far as the card allows); the first curve points can be left out of the GPU offset (**Exclude first**) |
| **More clock domains** | XBAR, SYS and VIDEO, plus XBAR voltage when the driver reports it |
| **Fans** | Driver auto, fixed speed or a custom curve with up to 8 points, hysteresis (0–10 °C) and polling interval (250–5000 ms); zero-RPM idle with its own gap (2–30 °C) where the card supports it |
| **Fan protection** | If a fan stops turning, Green Curve turns the custom curve off, hands the fan back to the driver and says so. If the driver does not take it back, it runs at 100% |
| **Rollback on errors** | When a change fails, Green Curve restores the previous values and says what really applies |
| **Tidy window** | On Windows, profiles and startup have their own groups, and the Apply button stands out while changes are waiting |
| **Profiles** | 5 slots per user, switched by global hotkey (e.g. `Ctrl+Alt+F2`); on Windows with names such as "Quiet", shown in the window, the tray and automation |
| **Safety question** | After applying, Green Curve asks on Windows whether everything works; without an answer the old values return, see [Keep these settings?](#keep-these-settings) |
| **New graphics cards** | Check list and careful write test for cards Green Curve does not know yet, see [New graphics cards](#new-graphics-cards) |
| **Automation** | On Windows, switches profile by the foreground app, see [Automatic profile switching](#automatic-profile-switching) |
| **Tray** | On Windows, minimizing sends Green Curve to the tray, where profiles can be switched directly; it can start minimized at logon |
| **Background service** | A service (`LocalSystem` on Windows, root systemd service on Linux) controls the card, the interface runs without admin rights |
| **Multiple users** | On Windows an administrator can share profiles with all accounts and restrict standard accounts to them |
| **Import and export** | Save and load profiles as `.gcprofile` files, capture the card's current settings into a profile |
| **Language** | English and German, switchable in the window on Windows; setup and the Linux terminal follow the system |
| **Command line** | Probe, apply profiles, print live values (output in English) |

### Locking points

Not every card can hold every clock at every point. Green Curve tells you beforehand what works:

- **Checkbox tooltip (Windows):** hovering a lock checkbox shows the clocks that point can be flattened or pinned at.
- **Offer on Apply:** if a lock cannot hold, **Apply Changes** names the working clock range and offers to set a fitting clock or switch to **Pin** (fixed clock). Suggestions leave room for temperature drift.
- **Points beyond the limit:** if a curve point is further away than the driver allows, the message names each such point with the clock that works there, and **Apply Changes** offers to move them.
- **Curve already tuned:** when a profile is active, suggestions are estimates. You can take them, apply as entered anyway, or cancel. If it does not work as entered, the card is left at default settings.

<img width="560" alt="Lock checkbox tooltip with the possible clocks" src="docs/windows-lock-tooltip-en.png">
<img width="500" alt="Offer to set a lock to a clock that works" src="docs/windows-lock-offer-en.png">
<img width="500" alt="Offer to move curve points to clocks that work" src="docs/windows-curve-offer-en.png">
<img width="500" alt="Offer on a tuned curve: adjust, apply as entered or cancel" src="docs/windows-tuned-offer-en.png">

On Windows, Green Curve asks before high values (GPU from +200 MHz, memory from +2000 MHz, XBAR voltage from +25 mV) and before a reset. Curve points below 700 mV can be edited where the card allows it.

### Keep these settings?

On Windows, Green Curve asks after every **Apply Changes** of curve, clocks, memory or voltage whether everything works. **Keep** leaves the new values in place. If there is no answer for 20 seconds, for example because the picture is frozen, the settings from before return. **Do not ask again** switches this off; right-click **Apply Changes** to switch it back on.

<img width="440" alt="Question after applying, with the time running down" src="docs/windows-keep-en.png">

### Automatic profile switching

**Configure Auto-Profiles** (Windows only) holds up to 8 rules, the first match wins. A rule recognizes programs by executable name, window title, window class or fullscreen. There is also a default profile, delays against constant switching and a pause while the Green Curve window is open. Hotkeys cover all 5 slots; pressing the same hotkey a second time returns to automatic.

### New graphics cards

When Green Curve on Windows finds a card it does not know yet, a window of its own opens:

- **Check list:** it only reads curve, clocks, temperature, power and fans and shows which of them look right.
- **Write test:** if you agree, the clock is lowered by 15 MHz for a moment and restored at once. After that it is clear whether changes arrive on this card.
- **Report:** one click puts the results together as text for GitHub, without names, serial numbers or paths. It is only copied, never sent by itself.
- **Card list:** a signed list can enable new cards between two versions. It arrives with the update check, is used from the next start and can only point to a data layout the program already knows.

<img width="520" alt="Window for a new graphics card after a passed write test" src="docs/windows-new-card-en.png">

## What works and what doesn't

- **Tested on real hardware:** Windows x64 and Linux x64 (curve writes, power, fans).
- **Built but not yet tested on hardware:** Windows arm64 and Linux arm64.
- **Cards:** GeForce with Pascal, Turing, Ampere, Lovelace and Blackwell. Newer ones use a cautious fallback path, see [New graphics cards](#new-graphics-cards).
- **Grace/Blackwell parts (RTX Spark / GB10):** Green Curve probes each control domain read-only at startup and turns off what the platform does not offer (e.g. unified memory, platform-managed cooling).
- **Laptops:** if the system manages fans or power limit itself, that stays so; everything else works.
- **CMP cards (mining, e.g. 40HX):** experimental. They need a modified NVIDIA driver, and Green Curve points this out at startup.
- **Unsupported cards** are still read and written. Run the self-test first.

## Installing on Windows

**Setup (recommended):** `greencurve-<version>-windows-<arch>-setup.exe` installs to `%ProgramFiles%\Green Curve`, sets up the background service with administrator-only permissions and adds shortcuts and an entry under *Apps*. On an update it saves the active settings, replaces the files, restarts the service and restores the settings.

<img width="560" alt="Setup with the choice of shortcuts" src="docs/windows-setup-en.png">

Unattended install:

```powershell
greencurve-1.0.0-windows-x64-setup.exe /S
```

More switches: `/D=<path>` (install folder), `--no-start-menu`, `--desktop`, `--launch`, `--uninstall`.

**Portable:** extract the `.7z` into a folder only administrators can change (e.g. `C:\Program Files\Green Curve`), not into your user folder or *Downloads*. This copy only reports updates; you install them yourself. Then register the service from an elevated prompt:

```powershell
greencurve.exe --service-install
```

## Installing on Linux

**Setup script:**

```bash
tar xf greencurve-<version>-linux-<arch>.tar.xz
cd greencurve
sudo ./greencurve-setup.sh install
```

The script sets up the systemd service `greencurve.service`, creates the `greencurve` group, adds you to it, creates a menu launcher and links the program to `/usr/local/bin/greencurve`. Log out and back in afterwards (or run `newgrp greencurve`).

Members of `greencurve` may administer the graphics card, including the boot settings. Removing someone from the group keeps their boot settings; clear those separately first.

```bash
./greencurve-setup.sh status                   # service and socket state
sudo ./greencurve-setup.sh uninstall           # remove, keep settings
sudo ./greencurve-setup.sh uninstall --purge   # remove everything, including /var/lib/greencurve
```

**Packages:** ready packages exist for Arch, Debian/Ubuntu, Fedora and openSUSE, with the distribution in the file name (ARM64: `aarch64`, `arm64` for the `.deb`). They install the same files as the script, under `/usr`. Do not combine package and setup script: remove the script installation once beforehand, the settings stay.

```bash
sudo pacman -U greencurve-1.0.0-1-arch-x86_64.pkg.tar.zst     # Arch
sudo apt install ./greencurve-1.0.0-1-debian-amd64.deb        # Debian / Ubuntu
sudo dnf install ./greencurve-1.0.0-1-fedora-x86_64.rpm       # Fedora
sudo zypper install ./greencurve-1.0.0-1-suse-x86_64.rpm      # openSUSE
sudo systemctl enable --now greencurve.service                 # then start the service
sudo systemctl enable greencurve-resume.service                # settings after suspend as well
```

The NVIDIA driver must be installed separately. The Arch package may also end in `.pkg.tar.xz`; adjust the name in the command then. The rpm packages are unsigned; check them against the `.sha256` file next to them before installing. On Arch you can also build with [`packaging/arch/`](packaging/arch/) (`makepkg -si`, prebuilt files with `makepkg -si -p PKGBUILD.bin`).

### Terminal controls

`greencurve` (or `greencurve --tui`) starts the interface. Launched from a file manager, it opens itself in a terminal. The tabs are **VF CURVE**, **FAN CURVE**, **PROFILES** (**TOOLS** in narrow windows) and **ADVANCED**. The language follows `LC_ALL`, `LC_MESSAGES` or `LANG`.

| Key | Action |
|---|---|
| `Tab` / `Shift+Tab`, arrows | move focus |
| `Enter` | press a button or edit a number |
| `Ctrl+Page Up` / `Ctrl+Page Down` | switch tabs |
| `Home` / `End` | jump through the VF curve |
| `[` / `]` | select the previous / next saved profile (changes nothing yet) |
| `1`–`5` | select a profile slot directly |
| `L` / `G` / `S` | load profile into the editor / apply to the card / save editor to the profile |
| `R` / `I` / `F1` / `Q` | refresh / live sensors / key help / quit |

The full view needs a 72x24 terminal. Down to 40x8 a mini view with state and sensors still lets you select, load and apply profiles.

<img width="480" alt="Mini view in a small terminal" src="docs/linux-mini-en.png">

- **Select, load and apply are separate:** the arrows beside the slot in the footer only select, **L LOAD** loads into the editor, **G APPLY** applies. The footer names the slot that is in the editor.
- **Save asks first:** if the selected slot already holds another profile, **S SAVE** asks before replacing it. The mini view does not save.

<img width="883" alt="Question before replacing a saved profile" src="docs/linux-save-en.png">

### Settings at boot

The Linux service re-applies the last active settings at startup. In the interface, **PROFILES → Startup apply** picks a profile, the last applied settings or nothing, or use the command line:

```bash
greencurve --show-startup            # configured boot action and state
greencurve --startup-profile 3       # apply profile 3 at boot
greencurve --startup-profile last    # last applied settings (default)
greencurve --startup-profile none    # leave the card alone at boot
```

If you save the profile that applies at startup again, capture it from the card or import it, the new values also apply at the next start. An import into another configuration file (`--config`) does not change that.

Writes on Linux are safeguarded: the service records the settings first, verifies the curve after writing and rolls everything back if something fails.

## Windows: service and automatic apply

The background service (`greencurve-service.exe`) applies settings only on fixed occasions:

- **Logon:** the profile from **Apply profile at Windows logon**. Starting the interface can apply one too (**Apply profile on GUI start**).
- **Resume from standby:** curve, offsets, power and fans, once.
- **Driver restart:** once after a confirmed driver restart (including a driver update), if the system ran stable for at least 10 minutes since applying; a driver update restores sooner. After repeated crashes or TDR errors automatic apply stays locked until you apply again yourself, and Green Curve says so.
- **Service restart:** applies nothing, so an emergency stop cannot turn into a loop.
- Normal boost and temperature drift is never overwritten.
- **Only what the profile contains:** controls a profile leaves out stay untouched.
- **If it fails:** when automatic apply does not work, the window and the tray show the reason.

**Multiple users:** because the service runs as `LocalSystem`, Green Curve belongs in a protected folder such as `%ProgramFiles%\Green Curve\`.

- **Profiles for everyone:** as administrator, pick a profile and tick **Share with all users** (asks via UAC). It is stored in `%ProgramData%\Green Curve\shared-profiles.ini` and serves as the logon profile for accounts without their own. Every account can load it from **Shared profiles…**.
- **Restrict standard accounts:** right-click **Share with all users** → **Restrict standard users to shared profiles**, or run `greencurve.exe --set-restrict-shared 1` as administrator. The service then accepts only resets or shared profiles from standard accounts.

## Importing and exporting profiles

On Windows via **Profiles...**, in the Linux terminal via **FROM GPU** and **FILES**. Everything ends up in ordinary profile slots and then works with Load, the tray, hotkeys, automation and logon.

- **Import current GPU settings** captures what is on the card right now (e.g. set by another program). It shows curve, core clock, memory clock, power limit and further clock domains; you choose what to keep, how the curve is saved (flat, pinned clock or every point exactly) and the slot. Saving does not change the card. If another program pins the clock and the driver does not report it, start a game or benchmark and use **Detect clock lock under load**.
- **Export profiles to file** saves the ticked slots to a `.gcprofile` file, no graphics card needed.
- **Import profiles from file** reads `.gcprofile` files and older Green Curve settings files, shows which slots get replaced and leaves the editor alone. If a file does not say where it came from, it asks for the memory clock unit.

<img width="560" alt="Exporting profiles to a file" src="docs/windows-export-en.png">

## Command line

The examples are for Linux. On Windows the program is `greencurve.exe`; the differences are listed below.

```bash
greencurve --probe                  # check NVAPI/NVML, architecture and clock ranges
greencurve --self-test              # read-only test of the write paths
greencurve --gpu 0000:01:00.0 --tui # pick a card on multi-GPU systems
greencurve --tui                    # start the terminal interface
greencurve --dump-live              # all 128 curve points (live, base, target)
greencurve --json-live              # current state as JSON
greencurve --apply-config --profile 2  # apply profile 2 (without --profile the selected one)
greencurve --reset --apply-config   # clocks and voltage back to driver defaults
sudo ./greencurve --service-install # set up and verify the service
sudo greencurve --service-remove    # remove the service
```

**Different on Windows:**

- `--tui`, `--gpu`, `--profile`, `--dump-live`, `--json-live`, `--show-startup` and `--startup-profile` exist on Linux only.
- `--dump` and `--json` save the curve to `greencurve_vf_dump.txt` and `greencurve_curve.json`.
- `--apply-config` applies the logon profile, `--reset` resets without a further switch.
- `--share-slot N`, `--unshare-slot N` and `--set-machine-logon-slot N` manage shared profiles (as administrator).

Single values work on both systems, e.g. `--gpu-offset 100 --mem-offset 500 --power-limit 90 --fan auto` or a curve point with `--point76 2850`: directly on Windows, together with `--apply-config` on Linux. `--save-config` saves to the selected profile; on Linux with a custom `--config` it does not change a startup profile, use `--startup-profile N` for that. `--help` lists every switch.

Transfer and check profiles, also without a graphics card:

```bash
greencurve --export-profiles profiles.gcprofile --slots all
greencurve --import-profiles profiles.gcprofile --slots 1,2,3,4,5 --confirm-import
greencurve --capture-current captured.gcprofile --domains vf,memory,power --allow-partial --representation exact
greencurve --check-profile profiles.gcprofile --profile 1
```

| Option | Purpose |
|---|---|
| `--confirm-import` | import shows a preview first and asks for `IMPORT` |
| `--representation exact\|flatten\|pin` | save a captured curve exactly, flattened or as a pinned clock |
| `--observe-pin`, `--confirm-pin-mhz N` | measure a pinned clock under load and confirm or correct it |
| `--graphics-control p0\|global\|vf`, `--memory-control p0\|global` | preview a specific control during the check |
| `--convert-domain all` | convert values to this card's steps (otherwise the check exits with code 4) |
| `--restore-captured-tail` | turn a flattened or pinned captured tail back into its original offsets |
| `--prepare-curve prefix\|closest-target\|combined` | propose a compatible curve |
| `--output <file>` | save the result as a new file; source, profiles and card stay unchanged |
| `--legacy-format windows-ini\|linux-ini` | read an older Green Curve INI, with `--source-profiles`, `--legacy-memory-unit`, `--legacy-curve-semantics` |

`--check-profile` never applies anything and exits with code 3, because ownership, transition and recovery are checked by the service.

## Troubleshooting

```bash
greencurve --self-test                              # read-only: curve, controls, memory, control domains
greencurve --probe --probe-output gpu_probe.json    # report for unknown cards or drivers
sudo ./greencurve --clk-domain-dump > greencurve-clkdomains.txt 2>&1   # raw clock domains (Linux)
greencurve.exe --clk-domain-dump                    # Windows: saves clkdomains_dump.txt
```

- **Probe report** (on Windows the service must be running): NVAPI and PCI identifiers, selected curve backend, NVML state and raw results. Review for host details before sharing.
- **Clock-domain capture:** read-only, no service or restart needed, at most 1 MiB, without GPU UUID, host name, environment variables or paths. Windows stores it in `%LOCALAPPDATA%\Green Curve`. Exit code 2 (driver refused) still leaves a partial report.
- **Log:** `%LOCALAPPDATA%\Green Curve\greencurve_debug.txt` (Windows), `/var/lib/greencurve/` or the config folder (Linux). Size-capped, rotated, without account names or paths. Routine activity is summarized every 10 minutes; `GREEN_CURVE_DEBUG=verbose` records every detail. Turn off with `[debug] enabled=0` in `config.ini` or `GREEN_CURVE_DEBUG=0`.
- **Crash dumps (Windows):** stored next to the configuration, the service's in an administrator-only folder; `greencurve_service_crash_dumps.txt` names the location. Dumps can also appear for driver restarts that Green Curve recovered from cleanly. Keep the **Windows Error Reporting Service** (`WerSvc`) at *Manual*: it keeps local dumps even when sending to Microsoft is off ([Microsoft docs](https://learn.microsoft.com/en-us/windows/win32/wer/collecting-user-mode-dumps)).
- **Linux:** crash breadcrumbs go to the log and stderr, core dumps follow the system's `core_pattern`.

## What you can rely on

- **No telemetry:** no analytics, no tracking, no remote error reporting.
- **Network only for updates:** the update check is optional and asked about on first start. It only fetches version manifests and the card list from GitHub and never sends hardware data, profiles or settings.
- **Signed updates:** every release carries an ECDSA P-256 signed manifest with the size and SHA-256 of each file. Without a valid signature nothing is downloaded. **Install update** saves the active settings, replaces the files and restores them afterwards, never without your consent. The signature does not lapse: updates are found even when the last version is long ago.
- **The driver stays the driver's:** NVAPI and NVML come from the installed NVIDIA driver; Green Curve ships no driver files.
- **Separated privileges:** interface and service talk over a local named pipe (Windows) or a Unix socket with `0660 root:greencurve` (Linux).

**Antivirus false positives** such as `Trojan:Win32/Wacatac.B!ml`, `Gen:Variant` or `HEUR:Trojan...` happen: the files carry no commercial signature, and an elevated service that changes clocks and voltage and registers global hotkeys looks suspicious to heuristics. Remedies: compare the SHA-256 with the `.sha256` file next to the download, add the install folder to the exclusions, or [build it yourself](#building).

## Origin

Green Curve was created by [aufkrawall](https://github.com/aufkrawall/green-curve) and is licensed under the [MIT License](LICENSE). This repository continues from version 0.34.0; the original copyright and license are kept.

From version 0.35.0, updates come from this repository and are signed with its own key. Version 0.34.0 and the original's versions still look for updates at the original: to switch, run the setup from here once, after that the update function works as usual. Only the compilers are still downloaded from the original during the build, checked against fixed SHA-256 values. To support the original author, visit the original project's page.

## Safety warning

Changing clocks, the voltage curve, power limit and fans can cause instability, crashes, reduced lifespan or hardware damage. Take particular care with fan curves that cool too little. Use at your own risk; watch temperatures, stability and cooling.

## License and legal

- **License:** [MIT](LICENSE), copyright (c) 2026 aufkrawall, without warranty.
- **Trademarks:** NVIDIA, GeForce, Pascal, Turing, Ampere, Lovelace and Blackwell are trademarks of NVIDIA Corporation. Green Curve is an independent project not affiliated with NVIDIA.

## Building

```bash
python build.py
```

Needs Python 3.10 or newer. The script downloads pinned versions of Zig, llvm-mingw and 7-Zip into `compilers/`. The Windows MSVC-target variant additionally needs LLVM with `clang-cl` and `lld-link` installed (e.g. under `C:\Program Files\LLVM\bin`).

Output in `dist/`: `.7z` (Windows), `.tar.xz` (Linux), the setup `greencurve-<version>-windows-<arch>-setup.exe` and packages for Arch (`.pkg.tar.zst`), Debian/Ubuntu (`.deb`), Fedora and openSUSE (`.rpm`).

```bash
python build.py --target windows   # Windows only
python build.py --target linux     # Linux only
python build.py --check            # compile only, release outputs stay untouched
python build.py --test             # regression tests
```

---

<div align="center"><sub>Continued by <a href="https://github.com/Hiarni">Hiarni</a> · based on <a href="https://github.com/aufkrawall/green-curve">Green Curve</a> by aufkrawall · <a href="LICENSE">MIT License</a></sub></div>
