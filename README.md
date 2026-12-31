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

[**Herunterladen**](../../releases/latest) · [**Alle Versionen**](../../releases) · [**Änderungen**](CHANGELOG.md)

<sub>GeForce-Karten von Pascal bis Blackwell · Windows x64 und Linux x64 · braucht den NVIDIA-Treiber · Oberfläche Deutsch und Englisch</sub>

</div>

<img width="883" alt="Green Curve unter Windows: Kurve, Live-Sensoren, Punkte und Profile" src="docs/windows-main.png">

<details>
<summary>Weitere Fenster unter Windows: Lüfterkurve, weitere Taktbereiche, automatischer Profilwechsel, Profilname, Updates</summary>

<img width="420" alt="Eigene Lüfterkurve" src="docs/windows-fan.png">
<img width="440" alt="Weitere Taktbereiche XBAR, SYS und VIDEO" src="docs/windows-advanced.png">
<img width="560" alt="Regeln und Hotkeys für den automatischen Profilwechsel" src="docs/windows-auto-profiles.png">
<img width="360" alt="Profil benennen" src="docs/windows-profile-name.png">
<img width="400" alt="Update-Fenster" src="docs/windows-updates.png">

</details>

<details>
<summary>Linux-Oberfläche im Terminal (auch mit der Maus bedienbar)</summary>

<img width="883" alt="Reiter VF-KURVE im Terminal" src="docs/linux-vf.png">
<img width="883" alt="Reiter LÜFTERKURVE im Terminal" src="docs/linux-fan.png">
<img width="883" alt="Reiter PROFILE im Terminal" src="docs/linux-profiles.png">
<img width="883" alt="Reiter ERWEITERT im Terminal" src="docs/linux-advanced.png">

</details>

<sub>Alle Bilder zeigen Beispieldaten, keine Empfehlung für eine echte Karte.</sub>

## Schnellstart

1. **Windows:** `greencurve-<Version>-windows-x64-setup.exe` ausführen. **Linux:** das Paket deiner Distribution installieren oder das `.tar.xz` entpacken und `sudo ./greencurve-setup.sh install` ausführen.
2. Vor dem ersten Tuning einer neuen Karte, eines neuen Treibers oder einer neuen Architektur den Selbsttest laufen lassen. Er ändert nichts:
   `greencurve.exe --self-test` (Windows, als Administrator) oder `greencurve --self-test` (Linux).
3. Green Curve starten, Kurve, Takt oder Lüfter einstellen, **Übernehmen** drücken und in einem Profil speichern.

> Green Curve ändert Takt, Spannung, Powerlimit und Lüfter. Das kann instabil machen oder der Hardware schaden. Temperaturen und Stabilität im Blick behalten, siehe [Sicherheitshinweis](#sicherheitshinweis).

## Funktionen

| Bereich | Was es tut |
|---|---|
| **VF-Kurve** | Live-Kurve ansehen und einzelne Punkte ändern, unter Windows in einem eigenen Fenster, unter Linux im Terminal |
| **Kurve mit der Maus** | Unter Windows zeigt der Mauszeiger die Werte am Punkt, ein Klick springt in die Tabelle, Ziehen ändert den Takt. Eine dünne Linie zeigt den Standard der Karte |
| **Rückgängig** | Ein Knopf und `Strg+Z` nehmen unter Windows jede Eingabe zurück, solange sie noch nicht übernommen ist |
| **Punkte sperren** | 1. Klick: Kurve ab dem Punkt flach abschneiden · 2. Klick: Takt fest einstellen (über NVML) · 3. Klick: wieder lösen; Rechtsklick wählt direkt |
| **Hilfe bei Sperren** | Zeigt am Sperr-Haken und beim Anwenden, welche Takte dort gehen, und bietet einen passenden Wert an, siehe [Punkte sperren](#punkte-sperren) |
| **Live-Sensoren** | Takt, Temperatur, Leistung, Lüfter und geschätzte Kernspannung bleiben beim Einstellen sichtbar; abschaltbar |
| **Kleiner Verlauf** | Unter Windows stehen Temperatur, Takt und Leistung der letzten fünf Minuten in der Ecke des Diagramms |
| **Takt und Leistung** | Versatz für GPU-Takt und Speicher, Powerlimit von 50 bis 150 % (soweit die Karte es zulässt); die ersten Kurvenpunkte lassen sich vom GPU-Versatz ausnehmen (**Ohne erste**) |
| **Weitere Taktbereiche** | XBAR, SYS und VIDEO, dazu die XBAR-Spannung, wenn der Treiber sie meldet |
| **Lüfter** | Treiber-Automatik, fester Wert oder eigene Kurve mit bis zu 8 Punkten, Hysterese (0–10 °C) und Abfrage-Intervall (250–5000 ms); Lüfter-Stopp im Leerlauf mit eigenem Abstand (2–30 °C), wo die Karte das kann |
| **Lüfterschutz** | Bleibt ein Lüfter stehen, schaltet Green Curve die eigene Kurve ab, gibt ihn an den Treiber zurück und meldet es. Nimmt der Treiber ihn nicht zurück, läuft er mit 100 % |
| **Rücknahme bei Fehlern** | Scheitert eine Änderung, holt Green Curve die vorherigen Werte zurück und sagt, was wirklich gilt |
| **Übersichtliches Fenster** | Unter Windows stehen Profile und Startverhalten in eigenen Gruppen, der Knopf zum Anwenden wird bei offenen Änderungen hervorgehoben |
| **Profile** | 5 Plätze je Benutzer, Wechsel per globalem Hotkey (z. B. `Strg+Alt+F2`); unter Windows mit eigenen Namen wie „Leise“, sichtbar im Fenster, im Infobereich und bei der Automatik |
| **Sicherheitsfrage** | Nach dem Übernehmen fragt Green Curve unter Windows, ob alles normal läuft; ohne Antwort gelten wieder die alten Werte, siehe [Einstellungen behalten?](#einstellungen-behalten) |
| **Neue Grafikkarten** | Prüfliste und vorsichtiger Schreibtest für Karten, die Green Curve noch nicht kennt, siehe [Neue Grafikkarten](#neue-grafikkarten) |
| **Automatik** | Wechselt unter Windows das Profil nach dem Programm im Vordergrund, siehe [Automatischer Profilwechsel](#automatischer-profilwechsel) |
| **Infobereich** | Minimieren legt Green Curve unter Windows in den Infobereich, Profile lassen sich dort direkt wechseln; auf Wunsch startet es bei der Anmeldung schon minimiert |
| **Hintergrunddienst** | Ein Dienst (`LocalSystem` unter Windows, systemd-Dienst als root unter Linux) steuert die Karte, die Oberfläche läuft ohne Adminrechte |
| **Mehrere Benutzer** | Unter Windows kann ein Administrator Profile für alle Konten freigeben und Standardkonten darauf beschränken |
| **Import und Export** | Profile als `.gcprofile`-Datei sichern und laden, aktuelle Einstellungen der Karte in ein Profil übernehmen |
| **Sprache** | Deutsch und Englisch, unter Windows direkt im Fenster umschaltbar; Setup und Linux-Terminal folgen dem System |
| **Befehlszeile** | Abfragen, Profile anwenden, Live-Werte ausgeben (Ausgaben auf Englisch) |

### Punkte sperren

Nicht jede Karte kann an jedem Punkt jeden Takt halten. Green Curve sagt vorher, was geht:

- **Hinweis am Haken (Windows):** Mit der Maus über einem Sperr-Haken stehen die Takte, die sich an diesem Punkt flach abschneiden oder fest einstellen lassen.
- **Angebot beim Anwenden:** Kann eine Sperre nicht halten, nennt **Übernehmen** den möglichen Taktbereich und bietet an, einen passenden Takt zu setzen oder auf **Pin** (fester Takt) zu wechseln. Die Vorschläge lassen Luft für Temperaturschwankungen.
- **Punkte über der Grenze:** Liegt ein Kurvenpunkt weiter weg, als der Treiber erlaubt, nennt die Meldung jeden solchen Punkt mit dem Takt, der dort geht, und **Übernehmen** bietet an, sie dorthin zu verschieben.
- **Schon getunte Kurve:** Ist bereits ein Profil aktiv, sind die Vorschläge geschätzt. Du kannst sie annehmen, trotzdem wie eingegeben anwenden oder abbrechen. Klappt es wie eingegeben nicht, steht die Karte danach auf den Standardwerten.

<img width="560" alt="Hinweis am Sperr-Haken mit den möglichen Takten" src="docs/windows-lock-tooltip.png">
<img width="500" alt="Angebot, eine Sperre auf einen möglichen Takt zu setzen" src="docs/windows-lock-offer.png">
<img width="500" alt="Angebot, Kurvenpunkte auf mögliche Takte zu verschieben" src="docs/windows-curve-offer.png">
<img width="500" alt="Angebot bei schon getunter Kurve: anpassen, wie eingegeben anwenden oder abbrechen" src="docs/windows-tuned-offer.png">

Bei hohen Werten (GPU ab +200 MHz, Speicher ab +2000 MHz, XBAR-Spannung ab +25 mV) und vor dem Zurücksetzen fragt Green Curve unter Windows nach. Kurvenpunkte unter 700 mV lassen sich bearbeiten, wo die Karte es zulässt.

### Einstellungen behalten?

Unter Windows fragt Green Curve nach jedem **Übernehmen** von Kurve, Takt, Speicher oder Spannung, ob alles normal läuft. **Behalten** lässt die neuen Werte stehen. Kommt 20 Sekunden lang keine Antwort, etwa weil das Bild hängt, gelten wieder die Einstellungen von vorher. Mit **Nicht mehr fragen** lässt sich das abschalten; wieder einschalten geht mit Rechtsklick auf **Übernehmen**.

<img width="440" alt="Frage nach dem Übernehmen mit ablaufender Zeit" src="docs/windows-keep.png">

### Automatischer Profilwechsel

Unter **Automatik einrichten** (nur Windows) stehen bis zu 8 Regeln, die erste passende gilt. Eine Regel erkennt Programme an Dateiname, Fenstertitel, Fensterklasse oder Vollbild. Dazu gibt es ein Standardprofil, Wartezeiten gegen ständiges Umschalten und eine Pause, solange das Green-Curve-Fenster offen ist. Hotkeys gelten für alle 5 Plätze; derselbe Hotkey ein zweites Mal schaltet zurück auf Automatik.

### Neue Grafikkarten

Erkennt Green Curve unter Windows eine Karte, die es noch nicht kennt, öffnet sich ein eigenes Fenster:

- **Prüfliste:** Es liest Kurve, Takte, Temperatur, Leistung und Lüfter nur aus und zeigt, was davon passt.
- **Schreibtest:** Auf Wunsch wird der Takt kurz um 15 MHz gesenkt und sofort wieder zurückgestellt. Danach steht fest, ob Änderungen bei dieser Karte ankommen.
- **Bericht:** Ein Klick stellt die Ergebnisse als Text für GitHub zusammen, ohne Namen, Seriennummern oder Pfade. Er wird nur kopiert, nie von selbst gesendet.
- **Kartenliste:** Eine signierte Liste kann neue Karten auch zwischen zwei Versionen freischalten. Sie kommt mit der Update-Prüfung, gilt ab dem nächsten Start und kann nur auf einen Datenaufbau verweisen, den das Programm schon kennt.

<img width="520" alt="Fenster für eine neue Grafikkarte nach bestandenem Schreibtest" src="docs/windows-new-card.png">

## Was geht und was nicht

- **Geprüft auf echter Hardware:** Windows x64 und Linux x64 (Kurve schreiben, Leistung, Lüfter).
- **Nur gebaut, noch nicht auf Hardware geprüft:** Windows arm64 und Linux arm64.
- **Karten:** GeForce mit Pascal, Turing, Ampere, Lovelace und Blackwell. Neuere laufen über einen vorsichtigen Ersatzweg, siehe [Neue Grafikkarten](#neue-grafikkarten).
- **Grace/Blackwell-Chips (RTX Spark / GB10):** Green Curve prüft beim Start jeden Steuerbereich nur lesend und schaltet ab, was die Plattform nicht anbietet (z. B. gemeinsamer Speicher, plattformgesteuerte Kühlung).
- **Notebooks:** Regelt das System Lüfter oder Powerlimit selbst, bleibt das so; der Rest funktioniert.
- **CMP-Karten (Mining, z. B. 40HX):** nur ein Versuch. Sie brauchen einen veränderten NVIDIA-Treiber, Green Curve weist beim Start darauf hin.
- **Nicht unterstützte Karten** werden trotzdem gelesen und beschrieben. Vorher den Selbsttest laufen lassen.

## Installation unter Windows

**Setup (empfohlen):** `greencurve-<Version>-windows-<arch>-setup.exe` installiert nach `%ProgramFiles%\Green Curve`, richtet den Hintergrunddienst mit reinen Administrator-Rechten ein und legt Verknüpfungen und einen Eintrag unter *Apps* an. Bei einem Update sichert es die aktiven Einstellungen, tauscht die Dateien, startet den Dienst neu und stellt die Einstellungen wieder her.

<img width="560" alt="Setup mit der Auswahl der Verknüpfungen" src="docs/windows-setup.png">

Ohne Rückfragen installieren:

```powershell
greencurve-1.0.0-windows-x64-setup.exe /S
```

Weitere Schalter: `/D=<Pfad>` (Zielordner), `--no-start-menu`, `--desktop`, `--launch`, `--uninstall`.

**Portable:** Das `.7z` in einen Ordner entpacken, den nur Administratoren ändern dürfen (z. B. `C:\Program Files\Green Curve`), nicht in den Benutzerordner oder *Downloads*. Updates zeigt diese Version nur an, einspielen musst du sie selbst. Dann in einer Eingabeaufforderung als Administrator den Dienst einrichten:

```powershell
greencurve.exe --service-install
```

## Installation unter Linux

**Setup-Skript:**

```bash
tar xf greencurve-<Version>-linux-<arch>.tar.xz
cd greencurve
sudo ./greencurve-setup.sh install
```

Das Skript richtet den systemd-Dienst `greencurve.service` ein, legt die Gruppe `greencurve` an, nimmt dich dort auf, erstellt einen Starter im Menü und verlinkt das Programm nach `/usr/local/bin/greencurve`. Danach einmal ab- und wieder anmelden (oder `newgrp greencurve`).

Wer in der Gruppe `greencurve` ist, darf die Grafikkarte verwalten, auch die Einstellungen beim Systemstart. Wird jemand aus der Gruppe entfernt, bleiben seine Starteinstellungen bestehen; diese vorher getrennt löschen.

```bash
./greencurve-setup.sh status                   # Zustand von Dienst und Socket
sudo ./greencurve-setup.sh uninstall           # entfernen, Einstellungen bleiben
sudo ./greencurve-setup.sh uninstall --purge   # alles entfernen, auch /var/lib/greencurve
```

**Pakete:** Für Arch, Debian/Ubuntu, Fedora und openSUSE gibt es fertige Pakete, die Distribution steht im Dateinamen (ARM64: `aarch64`, beim `.deb` `arm64`). Sie installieren dasselbe wie das Skript, nur unter `/usr`. Paket und Setup-Skript nicht zusammen verwenden: Die Installation per Skript vorher einmal entfernen, die Einstellungen bleiben.

```bash
sudo pacman -U greencurve-1.0.0-1-arch-x86_64.pkg.tar.zst     # Arch
sudo apt install ./greencurve-1.0.0-1-debian-amd64.deb        # Debian / Ubuntu
sudo dnf install ./greencurve-1.0.0-1-fedora-x86_64.rpm       # Fedora
sudo zypper install ./greencurve-1.0.0-1-suse-x86_64.rpm      # openSUSE
sudo systemctl enable --now greencurve.service                 # danach den Dienst starten
sudo systemctl enable greencurve-resume.service                # Einstellungen auch nach dem Standby
```

Der NVIDIA-Treiber muss getrennt installiert sein. Das Arch-Paket kann auch auf `.pkg.tar.xz` enden, dann den Namen im Befehl anpassen. Die rpm-Pakete sind nicht signiert; prüfe sie vor der Installation mit der `.sha256`-Datei daneben. Unter Arch lässt sich auch mit [`packaging/arch/`](packaging/arch/) bauen (`makepkg -si`, fertige Dateien mit `makepkg -si -p PKGBUILD.bin`).

### Bedienung im Terminal

`greencurve` (oder `greencurve --tui`) startet die Oberfläche. Aus dem Dateimanager gestartet, öffnet sie sich selbst in einem Terminal. Es gibt die Reiter **VF-KURVE**, **LÜFTERKURVE**, **PROFILE** (in schmalen Fenstern **EXTRAS**) und **ERWEITERT**. Die Sprache folgt `LC_ALL`, `LC_MESSAGES` oder `LANG`.

| Taste | Wirkung |
|---|---|
| `Tab` / `Shift+Tab`, Pfeile | Fokus wechseln |
| `Enter` | Schaltfläche auslösen oder Zahl bearbeiten |
| `Strg+Bild auf` / `Strg+Bild ab` | Reiter wechseln |
| `Pos1` / `Ende` | durch die VF-Kurve springen |
| `[` / `]` | voriges / nächstes gespeichertes Profil auswählen (ändert noch nichts) |
| `1`–`5` | Profilplatz direkt auswählen |
| `L` / `G` / `S` | Profil in den Editor laden / auf die Karte anwenden / Editor im Profil speichern |
| `R` / `I` / `F1` / `Q` | neu einlesen / Live-Sensoren / Tastenhilfe / beenden |

Die volle Ansicht braucht ein Terminal mit 72x24 Zeichen. Bis hinunter auf 40x8 bleibt eine Mini-Ansicht mit Zustand und Sensoren, in der sich Profile auswählen, laden und anwenden lassen.

<img width="480" alt="Mini-Ansicht in einem kleinen Terminal" src="docs/linux-mini.png">

- **Auswählen, laden, anwenden sind getrennt:** Die Pfeile neben dem Platz in der Fußzeile wählen nur aus, **L LADEN** lädt in den Editor, **G ANWENDEN** wendet an. Die Fußzeile nennt den Platz, der gerade im Editor steht.
- **Speichern fragt nach:** Liegt im gewählten Platz schon ein anderes Profil, fragt **S SICHERN** vor dem Ersetzen. In der Mini-Ansicht wird nicht gespeichert.

<img width="883" alt="Nachfrage vor dem Ersetzen eines gespeicherten Profils" src="docs/linux-save.png">

### Einstellungen beim Systemstart

Der Linux-Dienst wendet beim Start die zuletzt aktiven Einstellungen an. In der Oberfläche unter **PROFILE → Beim Start** lässt sich ein Profil, die zuletzt angewendeten Einstellungen oder nichts wählen, oder per Befehl:

```bash
greencurve --show-startup            # eingestellte Startaktion und Zustand
greencurve --startup-profile 3       # Profil 3 beim Start anwenden
greencurve --startup-profile last    # zuletzt angewendete Einstellungen (Standard)
greencurve --startup-profile none    # Karte beim Start nicht anfassen
```

Speicherst du das Profil neu, das beim Start gilt, übernimmst es aus der Karte oder importierst es, gelten die neuen Werte auch beim nächsten Start. Ein Import in eine andere Konfigurationsdatei (`--config`) ändert daran nichts.

Schreiben ist unter Linux abgesichert: Der Dienst hält die Einstellungen vorher fest, prüft die Kurve nach dem Schreiben und nimmt alles zurück, wenn etwas schiefgeht.

## Windows: Dienst und automatisches Anwenden

Der Hintergrunddienst (`greencurve-service.exe`) wendet Einstellungen nur zu festen Anlässen an:

- **Anmeldung:** das Profil aus **Profil bei der Windows-Anmeldung**. Auf Wunsch wendet auch der Start der Oberfläche eines an (**Profil beim Programmstart**).
- **Aufwachen aus dem Standby:** einmal Kurve, Versatz, Leistung und Lüfter.
- **Treiber-Neustart:** einmal nach einem bestätigten Neustart des Treibers (auch nach einem Treiber-Update), wenn das System seit dem Anwenden mindestens 10 Minuten stabil lief; nach einem Treiber-Update auch früher. Nach wiederholten Abstürzen oder TDR-Fehlern bleibt das automatische Anwenden gesperrt, bis du selbst neu anwendest, und Green Curve sagt das.
- **Dienst-Neustart:** wendet nichts an, damit nach einem Notstopp keine Schleife entsteht.
- Normale Boost- und Temperaturschwankungen werden nie überschrieben.
- **Nur, was im Profil steht:** Was ein Profil nicht enthält, bleibt unverändert.
- **Wenn es nicht klappt:** Schlägt das automatische Anwenden fehl, steht der Grund im Fenster und im Infobereich.

**Mehrere Benutzer:** Weil der Dienst als `LocalSystem` läuft, gehört Green Curve in einen geschützten Ordner wie `%ProgramFiles%\Green Curve\`.

- **Profile für alle:** Als Administrator ein Profil wählen und **Für alle Benutzer freigeben** setzen (fragt per UAC). Es landet in `%ProgramData%\Green Curve\shared-profiles.ini` und gilt als Anmelde-Profil für Konten ohne eigenes. Alle Konten können es über **Freigegebene Profile...** laden.
- **Standardkonten beschränken:** Rechtsklick auf **Für alle Benutzer freigeben** → **Andere Benutzer auf freigegebene Profile beschränken**, oder als Administrator `greencurve.exe --set-restrict-shared 1`. Dann nimmt der Dienst von Standardkonten nur noch Zurücksetzen oder freigegebene Profile an.

## Profile importieren und exportieren

Unter Windows über **Profile...**, im Linux-Terminal über **EINLESEN** und **DATEI**. Alles landet in normalen Profilplätzen und funktioniert danach mit Laden, Infobereich, Hotkeys, Automatik und Anmeldung.

- **Aktuelle Einstellungen der Karte übernehmen** speichert, was gerade auf der Karte eingestellt ist (z. B. von einem anderen Programm). Es zeigt Kurve, Takt, Speicher, Powerlimit und weitere Taktbereiche; du wählst, was mitkommt, wie die Kurve gespeichert wird (flach, fester Takt oder jeder Punkt genau) und den Platz. Speichern ändert die Karte nicht. Hält ein anderes Programm den Takt fest und der Treiber meldet ihn nicht: ein Spiel oder einen Benchmark starten und **Taktsperre unter Last erkennen** nutzen.
- **Profile in Datei exportieren** speichert die gewählten Plätze in eine `.gcprofile`-Datei, auch ohne Grafikkarte.
- **Profile aus Datei importieren** liest `.gcprofile`-Dateien und ältere Green-Curve-Einstellungsdateien, zeigt, welche Plätze ersetzt werden, und ändert den Editor nicht. Steht in der Datei nicht, woher sie stammt, fragt es nach der Einheit des Speichertakts.

<img width="560" alt="Profile in eine Datei exportieren" src="docs/windows-export.png">

## Befehlszeile

Die Beispiele gelten für Linux. Unter Windows heißt das Programm `greencurve.exe`; was dort anders ist, steht darunter.

```bash
greencurve --probe                  # NVAPI/NVML, Architektur und Taktbereiche prüfen
greencurve --self-test              # nur lesender Test der Schreibwege
greencurve --gpu 0000:01:00.0 --tui # Karte bei mehreren GPUs wählen
greencurve --tui                    # Terminal-Oberfläche starten
greencurve --dump-live              # alle 128 Punkte der Kurve (live, Basis, Ziel)
greencurve --json-live              # aktuellen Zustand als JSON
greencurve --apply-config --profile 2  # Profil 2 anwenden (ohne --profile das gewählte)
greencurve --reset --apply-config   # Takt und Spannung auf Treiber-Standard
sudo ./greencurve --service-install # Dienst einrichten und prüfen
sudo greencurve --service-remove    # Dienst entfernen
```

**Unter Windows anders:**

- `--tui`, `--gpu`, `--profile`, `--dump-live`, `--json-live`, `--show-startup` und `--startup-profile` gibt es nur unter Linux.
- `--dump` und `--json` speichern die Kurve in `greencurve_vf_dump.txt` und `greencurve_curve.json`.
- `--apply-config` wendet das Anmelde-Profil an, `--reset` setzt ohne weiteren Schalter zurück.
- `--share-slot N`, `--unshare-slot N` und `--set-machine-logon-slot N` verwalten freigegebene Profile (als Administrator).

Einzelne Werte gehen auf beiden Systemen, z. B. `--gpu-offset 100 --mem-offset 500 --power-limit 90 --fan auto` oder ein Kurvenpunkt mit `--point76 2850`: unter Windows direkt, unter Linux zusammen mit `--apply-config`. `--save-config` speichert in das gewählte Profil; unter Linux ändert es mit eigenem `--config` kein Startprofil, dafür `--startup-profile N` angeben. Alle Schalter zeigt `--help`.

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
- **Protokoll:** `%LOCALAPPDATA%\Green Curve\greencurve_debug.txt` (Windows), `/var/lib/greencurve/` oder der Konfigurationsordner (Linux). Größenbegrenzt, rotiert, ohne Kontonamen und Pfade. Wiederkehrendes wird alle 10 Minuten zusammengefasst; jede Einzelheit gibt es mit `GREEN_CURVE_DEBUG=verbose`. Abschalten mit `[debug] enabled=0` in `config.ini` oder `GREEN_CURVE_DEBUG=0`.
- **Absturzabbilder (Windows):** liegen neben der Konfiguration, die des Dienstes in einem Ordner nur für Administratoren; `greencurve_service_crash_dumps.txt` nennt den Ort. Abbilder können auch bei Treiber-Neustarts entstehen, die Green Curve sauber abfängt. Den Dienst **Windows-Fehlerberichterstattung** (`WerSvc`) auf *Manuell* lassen: Er sichert lokale Abbilder, auch wenn das Senden an Microsoft aus ist ([Microsoft-Doku](https://learn.microsoft.com/en-us/windows/win32/wer/collecting-user-mode-dumps)).
- **Linux:** Absturzspuren stehen im Protokoll und auf stderr, Core-Dumps regelt das System (`core_pattern`).

## Darauf ist Verlass

- **Keine Telemetrie:** keine Statistik, kein Tracking, keine Fehlerberichte ins Netz.
- **Netz nur für Updates:** Die Update-Prüfung ist abschaltbar und fragt beim ersten Start. Sie lädt nur Versionsangaben und die Kartenliste von GitHub und sendet keine Hardware-Daten, Profile oder Einstellungen.
- **Signierte Updates:** Jede Version hat eine mit ECDSA P-256 signierte Liste mit Größe und SHA-256 jeder Datei. Ohne gültige Signatur wird nichts geladen. **Update installieren** sichert die aktiven Einstellungen, tauscht die Dateien und stellt sie danach wieder her, nie ohne deine Zustimmung. Die Signatur läuft nicht ab: Updates werden auch gefunden, wenn die letzte Version lange zurückliegt.
- **Treiber bleibt beim Treiber:** NVAPI und NVML kommen aus dem installierten NVIDIA-Treiber, Green Curve liefert keine Treiberdateien mit.
- **Getrennte Rechte:** Oberfläche und Dienst sprechen über eine lokale Named Pipe (Windows) oder einen Unix-Socket mit `0660 root:greencurve` (Linux).

**Virenscanner-Fehlalarme** wie `Trojan:Win32/Wacatac.B!ml`, `Gen:Variant` oder `HEUR:Trojan...` kommen vor: Die Dateien sind nicht kommerziell signiert, und ein Dienst mit Adminrechten, der Takt und Spannung ändert und globale Hotkeys setzt, wirkt auf Heuristiken verdächtig. Abhilfe: die SHA-256-Summe mit der `.sha256`-Datei neben dem Download vergleichen, den Installationsordner in die Ausnahmen aufnehmen oder [selbst bauen](#bauen).

## Grundlage

Green Curve stammt von [aufkrawall](https://github.com/aufkrawall/green-curve) und steht unter der [MIT-Lizenz](LICENSE). Dieses Repo führt den Stand 0.34.0 weiter; Copyright und Lizenz des Originals bleiben erhalten.

Ab Version 0.35.0 kommen Updates aus diesem Repo und sind mit einem eigenen Schlüssel signiert. Version 0.34.0 und die Versionen des Originals suchen noch beim Original nach Updates: Für den Wechsel einmal das Setup von hier ausführen, danach läuft die Update-Funktion wie gewohnt. Nur die Compiler lädt der Bau weiterhin vom Original, geprüft gegen feste SHA-256-Werte. Den ursprünglichen Autor unterstützen kannst du auf der Seite des Originals.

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
