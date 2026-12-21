<div align="center">

<img src="https://cdn.jsdelivr.net/gh/twitter/twemoji@14.0.2/assets/svg/1f1e9-1f1ea.svg" width="18" alt="DE"> <b>Deutsch</b> &nbsp;·&nbsp; <img src="https://cdn.jsdelivr.net/gh/twitter/twemoji@14.0.2/assets/svg/1f1ec-1f1e7.svg" width="18" alt="GB"> <a href="README.en.md">English</a>

<img src="packaging/arch/greencurve.png" width="112" alt="Green Curve">

# Green Curve

**Spannungs- und Taktkurve von NVIDIA-Grafikkarten live anpassen, unter Windows und Linux.**

VF-Kurve bearbeiten · Takt, Speicher und Powerlimit · Lüfterkurven · 5 Profile mit Hotkeys · automatischer Profilwechsel je Programm

![Version](https://img.shields.io/github/v/release/Hiarni/Green-Curve?label=Version&color=5b6cff)
![Windows](https://img.shields.io/badge/Windows-x64-0078d4?logo=windows&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-x64-fcc624?logo=linux&logoColor=black)
![C++](https://img.shields.io/badge/C%2B%2B-Win32_%7C_TUI-00599c?logo=cplusplus&logoColor=white)
![Lizenz](https://img.shields.io/badge/Lizenz-MIT-f5a623)

[**Herunterladen**](../../releases/latest) · [**Alle Versionen**](../../releases) · [**Änderungen**](CHANGELOG.md) (Englisch)

<sub>GeForce-Karten von Pascal bis Blackwell · Windows x64 und Linux x64 · braucht den NVIDIA-Treiber · Oberfläche Englisch</sub>

</div>

<img width="883" alt="Green Curve unter Windows" src="https://github.com/user-attachments/assets/0f3ef4c0-7962-406c-b439-783aa5c3349b" />

<details>
<summary>Linux-Oberfläche im Terminal (auch mit der Maus bedienbar)</summary>

<img width="1669" alt="Green Curve unter Linux" src="https://github.com/user-attachments/assets/ff2e28dd-523d-4c3d-ab9f-05838a387e4f" />

</details>

## Schnellstart

1. **Windows:** `greencurve-<Version>-windows-x64-setup.exe` ausführen. **Linux:** das Paket deiner Distribution installieren oder das `.tar.xz` entpacken und `sudo ./greencurve-setup.sh install` ausführen.
2. Vor dem ersten Tuning einer neuen Karte, eines neuen Treibers oder einer neuen Architektur den Selbsttest laufen lassen. Er ändert nichts:
   `greencurve.exe --self-test` (Windows, als Administrator) oder `greencurve --self-test` (Linux).
3. Green Curve starten, Kurve, Takt oder Lüfter einstellen, **Apply** drücken und in einem Profil speichern.

> Green Curve ändert Takt, Spannung, Powerlimit und Lüfter. Das kann instabil machen oder der Hardware schaden. Temperaturen und Stabilität im Blick behalten, siehe [Sicherheitshinweis](#sicherheitshinweis).

## Funktionen

| Bereich | Was es tut |
|---|---|
| **VF-Kurve** | Live-Kurve ansehen und einzelne Punkte ändern, unter Windows in einem eigenen Fenster, unter Linux im Terminal |
| **Punkte sperren** | 1. Klick: Kurve ab dem Punkt flach abschneiden · 2. Klick: Takt fest einstellen (über NVML) · 3. Klick: wieder lösen; Rechtsklick wählt direkt |
| **Takt und Leistung** | Versatz für GPU-Takt und Speicher, Powerlimit |
| **Weitere Taktbereiche** | XBAR, SYS und VIDEO, dazu die XBAR-Spannung, wenn der Treiber sie meldet |
| **Lüfter** | Treiber-Automatik, fester Wert oder eigene Kurve mit bis zu 8 Punkten, Hysterese und Abfrage-Intervall; Lüfter-Stopp im Leerlauf, wo die Karte das kann |
| **Profile** | 5 Plätze je Benutzer, Wechsel per globalem Hotkey (z. B. `Strg+Alt+F2`) |
| **Automatik** | Wechselt das Profil nach dem Programm im Vordergrund (Dateiname, Fenstertitel oder Vollbild) |
| **Hintergrunddienst** | Ein Dienst (`LocalSystem` unter Windows, systemd-Dienst als root unter Linux) steuert die Karte, die Oberfläche läuft ohne Adminrechte |
| **Mehrere Benutzer** | Unter Windows kann ein Administrator Profile für alle Konten freigeben und Standardkonten darauf beschränken |
| **Import und Export** | Profile als `.gcprofile`-Datei sichern und laden, aktuelle Einstellungen der Karte in ein Profil übernehmen |
| **Befehlszeile** | Abfragen, Profile anwenden, Live-Werte ausgeben (`--dump-live`, `--json-live`) |

## Was geht und was nicht

- **Geprüft auf echter Hardware:** Windows x64 und Linux x64 (Kurve schreiben, Leistung, Lüfter).
- **Nur gebaut, noch nicht auf Hardware geprüft:** Windows arm64 und Linux arm64.
- **Karten:** GeForce mit Pascal, Turing, Ampere, Lovelace und Blackwell. Neuere Architekturen laufen über einen vorsichtigen Ersatzweg.
- **Grace/Blackwell-Chips (RTX Spark / GB10):** Green Curve prüft beim Start jeden Steuerbereich nur lesend und schaltet ab, was die Plattform nicht anbietet (z. B. gemeinsamer Speicher, plattformgesteuerte Kühlung).
- **Nicht unterstützte Karten** werden trotzdem gelesen und beschrieben. Vorher den Selbsttest laufen lassen.

## Installation unter Windows

**Setup (empfohlen):** `greencurve-<Version>-windows-<arch>-setup.exe` installiert nach `%ProgramFiles%\Green Curve`, richtet den Hintergrunddienst mit reinen Administrator-Rechten ein und legt Verknüpfungen und einen Eintrag unter *Apps* an. Bei einem Update sichert es die aktiven Einstellungen, tauscht die Dateien, startet den Dienst neu und stellt die Einstellungen wieder her.

Ohne Rückfragen installieren:

```powershell
greencurve-0.34.0-windows-x64-setup.exe /S
```

Weitere Schalter: `/D=<Pfad>` (Zielordner), `--no-start-menu`, `--desktop`, `--launch`, `--uninstall`.

**Portable:** Das `.7z` in einen Ordner entpacken, den nur Administratoren ändern dürfen (z. B. `C:\Program Files\Green Curve`), nicht in den Benutzerordner oder *Downloads*. Dann in einer Eingabeaufforderung als Administrator den Dienst einrichten:

```powershell
greencurve.exe --service-install
```

## Installation unter Linux

**Setup-Skript:**

```bash
tar xf greencurve-<Version>-linux-<arch>.tar.xz
sudo ./greencurve-setup.sh install
```

Das Skript richtet den systemd-Dienst `greencurve.service` ein, legt die Gruppe `greencurve` an, nimmt dich dort auf, erstellt einen Starter im Menü und verlinkt das Programm nach `/usr/local/bin/greencurve`. Danach einmal ab- und wieder anmelden (oder `newgrp greencurve`).

Wer in der Gruppe `greencurve` ist, darf die Grafikkarte verwalten, auch die Einstellungen beim Systemstart. Wird jemand aus der Gruppe entfernt, bleiben seine Starteinstellungen bestehen; diese vorher getrennt löschen.

```bash
./greencurve-setup.sh status                   # Zustand von Dienst und Socket
sudo ./greencurve-setup.sh uninstall           # entfernen, Einstellungen bleiben
sudo ./greencurve-setup.sh uninstall --purge   # alles entfernen, auch /var/lib/greencurve
```

**Pakete:** Für Arch, Debian/Ubuntu, Fedora und openSUSE gibt es fertige Pakete, die Distribution steht im Dateinamen (ARM64: `aarch64`, beim `.deb` `arm64`). Sie installieren dasselbe wie das Skript, nur unter `/usr`.

```bash
sudo pacman -U greencurve-0.34.0-1-arch-x86_64.pkg.tar.zst     # Arch
sudo apt install ./greencurve-0.34.0-1-debian-amd64.deb        # Debian / Ubuntu
sudo dnf install ./greencurve-0.34.0-1-fedora-x86_64.rpm       # Fedora
sudo zypper install ./greencurve-0.34.0-1-suse-x86_64.rpm      # openSUSE
sudo systemctl enable --now greencurve.service                 # danach den Dienst starten
```

Der NVIDIA-Treiber muss getrennt installiert sein. Die rpm-Pakete des Original-Projekts sind mit dem Schlüssel in [`packaging/greencurve-packages.asc`](packaging/greencurve-packages.asc) signiert (Fingerabdruck `3398 3571 B8BE 81C7 8BF3  286A C852 B47E 8D7D D9D7`); vor der Installation einmal `sudo rpm --import packaging/greencurve-packages.asc`, prüfen mit `rpm -K <Datei>`. Selbst gebaute rpm-Pakete sind nicht signiert. Unter Arch lässt sich auch mit [`packaging/arch/`](packaging/arch/) bauen (`makepkg -si`, fertige Dateien mit `makepkg -si -p PKGBUILD.bin`).

### Bedienung im Terminal

`greencurve` (oder `greencurve --tui`) startet die Oberfläche. Aus dem Dateimanager gestartet, öffnet sie sich selbst in einem Terminal.

| Taste | Wirkung |
|---|---|
| `Tab` / `Shift+Tab`, Pfeile | Fokus wechseln |
| `Enter` | Schaltfläche auslösen oder Zahl bearbeiten |
| `Strg+Bild auf` / `Strg+Bild ab` | Reiter wechseln |
| `Pos1` / `Ende` | durch die VF-Kurve springen |
| `[` / `]`, `1`–`5` | Profil auswählen (ändert noch nichts) |
| `L` / `G` / `S` | Profil in den Editor laden / auf die Karte anwenden / Editor im Profil speichern |
| `R` / `I` / `F1` / `Q` | neu einlesen / Live-Sensoren / Tastenhilfe / beenden |

Die volle Ansicht braucht ein Terminal mit 72x24 Zeichen. Bis hinunter auf 40x8 bleibt eine Mini-Ansicht, in der sich Profile auswählen, laden und anwenden lassen.

### Einstellungen beim Systemstart

Der Linux-Dienst wendet beim Start die zuletzt aktiven Einstellungen an. In der Oberfläche unter **Profiles & Tools → Startup apply** lässt sich ein Profil, **Last applied** oder **Nothing** wählen, oder per Befehl:

```bash
greencurve --show-startup            # eingestellte Startaktion und Zustand
greencurve --startup-profile 3       # Profil 3 beim Start anwenden
greencurve --startup-profile last    # zuletzt angewendete Einstellungen (Standard)
greencurve --startup-profile none    # Karte beim Start nicht anfassen
```

Schreiben ist unter Linux abgesichert: Der Dienst hält die Einstellungen vorher fest, prüft die Kurve nach dem Schreiben und nimmt alles zurück, wenn etwas schiefgeht.

## Windows: Dienst und automatisches Anwenden

Der Hintergrunddienst (`greencurve-service.exe`) wendet Einstellungen nur zu festen Anlässen an:

- **Anmeldung:** das Anmelde-Profil des Kontos.
- **Aufwachen aus dem Standby:** einmal Kurve, Versatz, Leistung und Lüfter.
- **Treiber-Neustart:** einmal nach einem bestätigten Neustart des Treibers (auch nach einem Treiber-Update), wenn das System seit dem Anwenden mindestens 10 Minuten stabil lief; nach einem Treiber-Update auch früher. Nach wiederholten Abstürzen oder TDR-Fehlern bleibt das automatische Anwenden gesperrt, bis du selbst neu anwendest, und Green Curve sagt das.
- **Dienst-Neustart:** wendet nichts an, damit nach einem Notstopp keine Schleife entsteht.
- Normale Boost- und Temperaturschwankungen werden nie überschrieben.

**Mehrere Benutzer:** Weil der Dienst als `LocalSystem` läuft, gehört Green Curve in einen geschützten Ordner wie `%ProgramFiles%\Green Curve\`.

- **Profile für alle:** Als Administrator ein Profil wählen und **Share slot N with all users** setzen (fragt per UAC). Es landet in `%ProgramData%\Green Curve\shared-profiles.ini` und gilt als Anmelde-Profil für Konten ohne eigenes. Alle Konten können es über **Shared profiles…** laden.
- **Standardkonten beschränken:** Rechtsklick auf **Share with all users** → **Restrict standard users to shared profiles**, oder als Administrator `greencurve.exe --set-restrict-shared 1`. Dann nimmt der Dienst von Standardkonten nur noch Zurücksetzen oder freigegebene Profile an.

## Profile importieren und exportieren

Unter Windows über **Profiles...**, im Linux-Terminal über **FROM GPU** und **FILES**. Alles landet in normalen Profilplätzen und funktioniert danach mit Laden, Infobereich, Hotkeys, Automatik und Anmeldung.

- **Import current GPU settings** übernimmt, was gerade auf der Karte eingestellt ist (z. B. von einem anderen Programm). Es zeigt Kurve, Takt, Speicher, Powerlimit und weitere Taktbereiche; du wählst, was mitkommt, wie die Kurve gespeichert wird (flach, fester Takt oder jeder Punkt genau) und den Platz. Speichern ändert die Karte nicht. Hält ein anderes Programm den Takt fest und der Treiber meldet ihn nicht: ein Spiel oder einen Benchmark starten und **Detect clock lock under load** nutzen.
- **Export profiles to file** speichert die gewählten Plätze in eine `.gcprofile`-Datei, auch ohne Grafikkarte.
- **Import profiles from file** liest `.gcprofile`-Dateien und ältere Green-Curve-Einstellungsdateien, zeigt, welche Plätze ersetzt werden, und ändert den Editor nicht.

## Befehlszeile

Unter Windows dieselben Befehle mit `greencurve.exe`.

```bash
greencurve --probe                  # NVAPI/NVML, Architektur und Taktbereiche prüfen
greencurve --self-test              # nur lesender Test der Schreibwege
greencurve --gpu 0000:01:00.0 --tui # Karte bei mehreren GPUs wählen
greencurve --tui                    # Terminal-Oberfläche starten
greencurve --dump-live              # alle 128 Punkte der Kurve (live, Basis, Ziel)
greencurve --json-live              # aktuellen Zustand als JSON
greencurve --apply-config           # aktives Profil anwenden
greencurve --reset --apply-config   # Takt und Spannung auf Treiber-Standard
sudo ./greencurve --service-install # Dienst einrichten und prüfen
sudo greencurve --service-remove    # Dienst entfernen
```

Profile übertragen und prüfen, auch ohne Grafikkarte:

```bash
greencurve --export-profiles profiles.gcprofile --slots all
greencurve --import-profiles profiles.gcprofile --slots 1,2,3,4,5 --confirm-import
greencurve --capture-current captured.gcprofile --domains vf,memory,power --allow-partial --representation exact
greencurve --check-profile profiles.gcprofile --profile 1
```

| Option | Wofür |
|---|---|
| `--confirm-import` | Import zeigt erst eine Vorschau und fragt nach `IMPORT` |
| `--representation exact\|flatten\|pin` | Kurve beim Übernehmen genau, flach oder als fester Takt speichern |
| `--observe-pin`, `--confirm-pin-mhz N` | festen Takt unter Last messen und bestätigen oder korrigieren |
| `--graphics-control p0\|global\|vf`, `--memory-control p0\|global` | bei der Prüfung eine bestimmte Steuerung ansehen |
| `--convert-domain all` | Werte auf die Schritte dieser Karte umrechnen (Prüfung meldet sonst Code 4) |
| `--restore-captured-tail` | flach geschnittenes oder festes Kurvenende wieder in die ursprünglichen Werte verwandeln |
| `--prepare-curve prefix\|closest-target\|combined` | passende Kurve vorschlagen |
| `--output <Datei>` | Ergebnis als neue Datei speichern; Quelle, Profile und Karte bleiben unverändert |
| `--legacy-format windows-ini\|linux-ini` | ältere Green-Curve-INI lesen, dazu `--source-profiles`, `--legacy-memory-unit`, `--legacy-curve-semantics` |

`--check-profile` wendet nie etwas an und endet mit Code 3, weil Besitz, Übergang und Wiederherstellung erst der Dienst prüft.

## Fehlersuche

```bash
greencurve --self-test                              # nur lesend: Kurve, Steuerung, Speicher, Steuerbereiche
greencurve --probe --probe-output gpu_probe.json    # Bericht für unbekannte Karten oder Treiber
sudo ./greencurve --clk-domain-dump > greencurve-clkdomains.txt 2>&1   # Taktbereiche roh (Linux)
greencurve.exe --clk-domain-dump                    # Windows: speichert clkdomains_dump.txt
```

- **Probe-Bericht** (unter Windows muss der Dienst laufen): NVAPI- und PCI-Kennungen, gewählter Kurven-Weg, NVML-Zustand und Rohdaten. Vor dem Weitergeben auf Hostdaten durchsehen.
- **Taktbereich-Mitschnitt:** nur lesend, ohne Dienst und Neustart, höchstens 1 MiB, ohne GPU-UUID, Hostname, Umgebungsvariablen und Pfade. Windows legt ihn in `%LOCALAPPDATA%\Green Curve` ab. Bei Code 2 (Treiber verweigert) bleibt ein Teilbericht.
- **Protokoll:** `%LOCALAPPDATA%\Green Curve\greencurve_debug.txt` (Windows), `/var/lib/greencurve/` oder der Konfigurationsordner (Linux). Größenbegrenzt, rotiert, ohne Kontonamen und Pfade. Abschalten mit `[debug] enabled=0` in `config.ini` oder `GREEN_CURVE_DEBUG=0`.
- **Absturzabbilder (Windows):** liegen neben der Konfiguration, die des Dienstes in einem Ordner nur für Administratoren; `greencurve_service_crash_dumps.txt` nennt den Ort. Abbilder können auch bei Treiber-Neustarts entstehen, die Green Curve sauber abfängt. Den Dienst **Windows-Fehlerberichterstattung** (`WerSvc`) auf *Manuell* lassen: Er sichert lokale Abbilder, auch wenn das Senden an Microsoft aus ist ([Microsoft-Doku](https://learn.microsoft.com/en-us/windows/win32/wer/collecting-user-mode-dumps)).
- **Linux:** Absturzspuren stehen im Protokoll und auf stderr, Core-Dumps regelt das System (`core_pattern`).

## Darauf ist Verlass

- **Keine Telemetrie:** keine Statistik, kein Tracking, keine Fehlerberichte ins Netz.
- **Netz nur für Updates:** Die Update-Prüfung ist abschaltbar und fragt beim ersten Start. Sie lädt nur Versionsangaben von GitHub und sendet keine Hardware-Daten, Profile oder Einstellungen.
- **Signierte Updates:** Jede Version hat eine mit ECDSA P-256 signierte Liste mit Größe und SHA-256 jeder Datei. Ohne gültige Signatur wird nichts geladen. **Install** sichert die aktiven Einstellungen, tauscht die Dateien und stellt sie danach wieder her, nie ohne deine Zustimmung.
- **Treiber bleibt beim Treiber:** NVAPI und NVML kommen aus dem installierten NVIDIA-Treiber, Green Curve liefert keine Treiberdateien mit.
- **Getrennte Rechte:** Oberfläche und Dienst sprechen über eine lokale Named Pipe (Windows) oder einen Unix-Socket mit `0660 root:greencurve` (Linux).

**Virenscanner-Fehlalarme** wie `Trojan:Win32/Wacatac.B!ml`, `Gen:Variant` oder `HEUR:Trojan...` kommen vor: Die Dateien sind nicht kommerziell signiert, und ein Dienst mit Adminrechten, der Takt und Spannung ändert und globale Hotkeys setzt, wirkt auf Heuristiken verdächtig. Abhilfe: SHA-256 oder Herkunftsnachweis prüfen (`gh attestation verify <Datei> --repo <Besitzer>/<Repo>` mit dem Repo, aus dem die Datei stammt), den Installationsordner in die Ausnahmen aufnehmen oder [selbst bauen](#bauen).

## Grundlage

Green Curve stammt von [aufkrawall](https://github.com/aufkrawall/green-curve) und steht unter der [MIT-Lizenz](LICENSE). Dieses Repo führt den Stand 0.34.0 weiter; Copyright und Lizenz des Originals bleiben erhalten.

Noch zeigt manches auf das Original: Die eingebaute Update-Prüfung, der Herausgeber im Installer, die Arch-Paketdateien und der Download der Compiler beim Bauen verweisen auf `aufkrawall/green-curve`, ebenso der rpm-Signaturschlüssel. Fertige Versionen und Spenden für den ursprünglichen Autor gibt es dort.

## Sicherheitshinweis

Takt, Spannungskurve, Powerlimit und Lüfter zu ändern kann zu Instabilität, Abstürzen, kürzerer Lebensdauer oder Schäden an der Hardware führen. Vorsicht besonders bei Lüfterkurven mit zu wenig Kühlung. Nutzung auf eigene Gefahr; Temperaturen, Stabilität und Kühlung beobachten.

## Lizenz und Rechtliches

- **Lizenz:** [MIT](LICENSE), Copyright (c) 2026 aufkrawall, ohne Gewähr.
- **Marken:** NVIDIA, GeForce, Pascal, Turing, Ampere, Lovelace und Blackwell sind Marken der NVIDIA Corporation. Green Curve ist ein unabhängiges Projekt ohne Verbindung zu NVIDIA.

## Bauen

```bash
python build.py
```

Braucht Python 3.10 oder neuer. Zig, llvm-mingw und 7-Zip lädt das Skript in festen Versionen nach `compilers/`. Für die Windows-Variante mit MSVC-Ziel muss zusätzlich LLVM mit `clang-cl` und `lld-link` installiert sein (z. B. unter `C:\Program Files\LLVM\bin`).

Ergebnis unter `dist/`: `.7z` (Windows), `.tar.xz` (Linux), Setup `greencurve-<Version>-windows-<arch>-setup.exe` und Pakete für Arch (`.pkg.tar.zst`), Debian/Ubuntu (`.deb`), Fedora und openSUSE (`.rpm`).

```bash
python build.py --target windows   # nur Windows
python build.py --target linux     # nur Linux
python build.py --check            # nur übersetzen, Ergebnisse bleiben unverändert
python build.py --test             # Regressionstests
```

---

<div align="center"><sub>Weiterentwickelt von <a href="https://github.com/Hiarni">Hiarni</a> · auf Grundlage von <a href="https://github.com/aufkrawall/green-curve">Green Curve</a> von aufkrawall · <a href="LICENSE">MIT-Lizenz</a></sub></div>
