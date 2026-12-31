# Änderungen

Deutsch · [English](CHANGELOG.en.md)

Die Versionen bis 0.34.0 stehen nur in der [englischen Fassung](CHANGELOG.en.md).

## 0.35.0

Mehr Zuverlässigkeit und Sicherheit für den Hintergrunddienst, das Setup, die Update-Funktion und den Linux-Dienst.

- **Updates:** Die Update-Prüfung nutzt jetzt dieses Repo und einen eigenen Signaturschlüssel. Installationen bis 0.34.0 fragen noch beim Original nach: Für den Wechsel einmal das Setup dieser Version ausführen.
- **Zuverlässiger Dienst:** Nach einem Treiberfehler, einem abgelehnten Anwenden oder einem gescheiterten Update bleiben Karte und Lüfter in einem sauberen Zustand.
- **Robusteres Setup:** Es wartet auf ein belegtes Programm oder bricht sauber ab, statt halb zu installieren.
- **Mehr Sicherheit:** Programme bekommen beim Hintergrunddienst nur die nötigen Rechte, und er ändert Dateien in Benutzerordnern nur mit den Rechten des jeweiligen Benutzers.
- **Startprofil unter Linux:** Erfasste und importierte Profile gelten auch beim Start.

<details>
<summary><picture><img align="absmiddle" src="https://cdn.jsdelivr.net/gh/Hiarni/Green-Curve@main/docs/badges/fix-de-45.svg" alt="45 Fehlerbehebungen – Liste anzeigen"></picture></summary>

<br>

| Bereich | Was jetzt besser ist |
|:--|:--|
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Verweigert der Treiber nach einem fehlgeschlagenen Anwenden die Rückgabe des Lüfters, läuft er mit 100 % statt mit der letzten Handdrehzahl |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Eine laufende Lüfterkurve regelt weiter, wenn das Anwenden vor der ersten Änderung stoppt; während eines Updates läuft der Lüfter mit 100 %, falls der Treiber ihn nicht übernimmt |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Die Warnung zum Lüfter wird bei langen Fehlermeldungen nicht mehr abgeschnitten |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Auch ohne gemeldeten Lüftermodus läuft der Lüfter mit 100 %, wenn der Treiber ihn beim Update nicht übernimmt; kein Kühlungsalarm ohne steuerbaren Lüfter |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Nach einem Treiberfehler bleibt der Lüfter nicht mehr auf der letzten Handdrehzahl stehen, wenn der Dienst sich nicht sauber neu starten kann |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Gesperrte Lüfterfelder werden nicht mehr kurz freigegeben |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Nach dem Umschalten gelten die Kurvenpunkte und Grenzen der gewählten Karte |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Ein wartender Reset geht beim Umschalten der Karte nicht mehr verloren |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Ein wartendes Anwenden geht beim automatischen Kartenabgleich nicht mehr verloren |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Grenzen einer anderen Karte gelten nach einem Treiberfehler nicht mehr |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Kein Fehler mehr, wenn der Treiber die Kurve nur Punkt für Punkt angenommen hat |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Nach einer gescheiterten Treiber-Wiederherstellung funktionieren Anwenden und Zurücksetzen wieder |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Sehr große Abschnitte anderer Profile bleiben beim Speichern vollständig erhalten |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Ein Sperrpunkt außerhalb der Kurve wird abgelehnt statt verschoben |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Ein Profil zu veröffentlichen kostet beim nächsten Dienststart nicht mehr alle geteilten Profile |
| <picture><img src="https://img.shields.io/badge/Fenster-EC4899?style=flat-square" alt="Fenster"></picture> | Beim Öffnen aus dem Infobereich zeigt das Fenster den aktuellen Zustand |
| <picture><img src="https://img.shields.io/badge/Fenster-EC4899?style=flat-square" alt="Fenster"></picture> | Ein nicht passender oder ablehnender Dienst wird benannt, statt endlos zu warten |
| <picture><img src="https://img.shields.io/badge/Fenster-EC4899?style=flat-square" alt="Fenster"></picture> | Hinter einem Dialog verpasste Aktualisierungen werden nachgeholt |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Ein Programm, das sich verbindet und gleich wieder geht, kostet den Dienst keinen Verbindungsplatz mehr |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Eine gescheiterte Einrichtung gibt den Ordner wieder frei, „Manuell“ bleibt „Manuell“ |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Der Dienst wartet nicht mehr endlos, wenn ein anderes Programm die Konfiguration sperrt |
| <picture><img src="https://img.shields.io/badge/Sicherheit-EF4444?style=flat-square" alt="Sicherheit"></picture> | Programme bekommen auf die Verbindung zum Dienst nur noch die nötigen Rechte |
| <picture><img src="https://img.shields.io/badge/Sicherheit-EF4444?style=flat-square" alt="Sicherheit"></picture> | Eine Anmeldung im Hintergrund ersetzt nicht mehr das wartende Profil des aktiven Benutzers |
| <picture><img src="https://img.shields.io/badge/Sicherheit-EF4444?style=flat-square" alt="Sicherheit"></picture> | Der Dienst ändert Dateien im Ordner eines Benutzers nur noch mit dessen Rechten |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Update-Einstellungen werden in einem Schritt gespeichert, Fehler dabei gemeldet |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Ein Monat ohne erfolgreiche Prüfung wird gemeldet, portable Kopien aktualisieren keine getrennte Installation |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Update-Prüfung auch ohne TLS 1.3, gescheiterte Downloads werden bald wiederholt |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Eine gespeicherte Update-Einstellung wird nicht mehr als Fehler gemeldet |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Einstellungen eines gescheiterten Updates kommen später nicht mehr ungefragt zurück |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Nach dem Update schreibt nur noch die Wiederherstellung, und ein Fehlschlag wird gemeldet |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Installieren friert das Fenster nicht mehr ein und warnt vor nicht angewendeten Änderungen; das Häkchen zeigt den echten Stand |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Ein geglücktes Update wird nicht mehr als gescheitert gemeldet |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Während eines Updates geöffnete Fenster stören es nicht mehr, ein geladenes Paket bleibt erhalten |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Meldungen des Setups bleiben bei jedem Ordnernamen lesbar |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Falsche Aufrufe im stillen Betrieb antworten ohne Fenster |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Setup wartet auf ein belegtes Programm oder bricht sauber ab, der alte Stand bleibt heil |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Ein Doppelklick startet die Installation nicht mehr ungesehen, Abmelden wartet auf das Setup |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Abgewiesene Verbindungen fluten das Protokoll nicht mehr, volle Systeme treiben den Dienst nicht mehr auf 100 % CPU |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Unlesbare Statusdateien werden aufgehoben statt gelöscht, Reste abgebrochener Schreibvorgänge entfernt |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Entfernen des Dienstes meldet Reste, Neuinstallation startet auch nach Abstürzen der alten Version |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Das Entfernen des Dienstes meldet keinen Erfolg mehr, wenn systemd nicht antwortet |
| <picture><img src="https://img.shields.io/badge/Einstellungen-64748B?style=flat-square" alt="Einstellungen"></picture> | Unterbrochenes Speichern der Update-Einstellungen kostet keine geteilten Profile mehr |
| <picture><img src="https://img.shields.io/badge/Einstellungen-64748B?style=flat-square" alt="Einstellungen"></picture> | Sicherungsprogramme lassen Konfiguration und exportierte Profile nicht mehr aus |
| <picture><img src="https://img.shields.io/badge/Protokoll-64748B?style=flat-square" alt="Protokoll"></picture> | Nach dem Ausschalten des Protokolls lässt sich die Datei löschen |
| <picture><img src="https://img.shields.io/badge/Anleitung-64748B?style=flat-square" alt="Anleitung"></picture> | Anleitung und Änderungen liegen Archiven und Paketen auf Deutsch und Englisch bei |

</details>

### Hinweise zur Kompatibilität

Konfiguration und Profile bleiben kompatibel. App und Dienst gemeinsam aktualisieren: Eine portable Kopie bis 0.34.0 kann sich ohne Administratorrechte nicht mehr mit dem neuen Dienst verbinden.

### Downloads und Prüfung

- **Windows:** Das Setup ausführen oder `.7z` als portable Kopie nutzen.
- **Linux:** Das Paket der eigenen Distribution installieren oder `.tar.xz` entpacken und `greencurve-setup.sh` starten.
- **Prüfung:** Mit den `.sha256`-Dateien vergleichen. Das Release ist lokal gebaut, ohne Herkunftsnachweis; die rpm-Pakete sind nicht signiert.

**Alle Änderungen:** [0.34.0...0.35.0](https://github.com/Hiarni/Green-Curve/compare/0.34.0...0.35.0)
