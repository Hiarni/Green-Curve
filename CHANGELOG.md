# Änderungen

Deutsch · [English](CHANGELOG.en.md)

Die Versionen bis 0.34.0 stehen nur in der [englischen Fassung](CHANGELOG.en.md).

## Unreleased

Mehr Zuverlässigkeit und Sicherheit für den Hintergrunddienst, die Update-Funktion und den Linux-Dienst.

### Geändert

- **Updates:** Die Update-Prüfung nutzt jetzt dieses Repo und einen eigenen Signaturschlüssel. Installationen bis 0.34.0 fragen noch beim Original nach: Für den Wechsel einmal das Setup dieser Version ausführen.
- **Dokumentation:** Änderungen und Anleitung gibt es auf Deutsch und Englisch, auch in den Archiven und Paketen.

### Behoben

- **Lüfter nach fehlgeschlagenem Anwenden:** Nimmt der Treiber den Lüfter nicht zurück, läuft er jetzt mit 100 % und die Meldung sagt es, statt bei der letzten Handdrehzahl zu bleiben.
- **Lüfter nach abgelehntem Anwenden:** Eine laufende Lüfterkurve regelt weiter, und während eines Updates läuft der Lüfter mit 100 %, falls der Treiber ihn nicht übernimmt.
- **Mehrere Grafikkarten:** Nach dem Umschalten gelten die Kurvenpunkte und Grenzen der gewählten Karte, und ein wartender Reset geht nicht mehr verloren.
- **Anwenden:** Kein Fehler mehr, wenn der Treiber die Kurve nur Punkt für Punkt angenommen hat.
- **Geteilte Profile:** Ein Profil zu veröffentlichen kostet beim nächsten Dienststart nicht mehr alle geteilten Profile.
- **Öffnen aus dem Infobereich:** Das Fenster zeigt den aktuellen Zustand der Karte.
- **Update aus der App:** Für ein gescheitertes Update gesicherte Einstellungen kommen später nicht mehr zurück, eine misslungene Wiederherstellung wird gemeldet, und Installieren friert das Fenster nicht mehr ein.
- **Verschiedene Versionen:** Das Fenster nennt einen nicht passenden Hintergrunddienst, statt endlos zu warten.
- **Setup:** Es wartet auf ein belegtes Programm oder bricht sauber ab, seine Meldungen bleiben bei jedem Ordnernamen lesbar, und ein Doppelklick startet es nicht mehr ungesehen.
- **Nach einem Treiberfehler:** Anwenden und Zurücksetzen funktionieren wieder, wenn die automatische Wiederherstellung gescheitert ist.
- **Profile:** Beim Speichern bleiben sehr große Abschnitte anderer Profile vollständig, und ein Sperrpunkt außerhalb der Kurve wird abgelehnt statt verschoben.
- **Linux-Dienst:** Ein Programm, das sich ständig neu verbindet, flutet das Protokoll nicht mehr und verursacht keine 100 % CPU mehr.
- **Gespeicherter Zustand unter Linux:** Eine Datei, die der Dienst nicht lesen kann, etwa aus einer neueren Version, wird aufgehoben statt gelöscht.
- **Startprofil unter Linux:** Erfasste und importierte Profile gelten auch beim Start.
- **Eigene Ordner:** Schrägstriche im Pfad führen nicht mehr dazu, dass ein Update das laufende Fenster übersieht.
- **Updates:** Sie funktionieren auch unter Windows ohne TLS 1.3, gescheiterte Downloads werden bald wiederholt, ein Monat ohne erfolgreiche Prüfung wird gemeldet, und eine portable Kopie aktualisiert keine getrennte Installation mehr.
- **Gespeicherte Dateien:** Sicherungsprogramme lassen Konfiguration und exportierte Profile nicht mehr aus.
- **Linux:** Das Entfernen des Dienstes meldet, was übrig bleibt, und eine Neuinstallation startet auch nach mehreren Abstürzen der alten Version.

### Sicherheit

- **Verbindung zum Dienst:** Programme, die mit dem Hintergrunddienst sprechen, bekommen nur die nötigen Rechte.
- **Dateien in Benutzerordnern:** Der Hintergrunddienst ändert sie nur noch mit den Rechten des jeweiligen Benutzers.
- **Mehrere angemeldete Benutzer:** Eine Anmeldung im Hintergrund ersetzt nicht mehr das wartende Profil des aktiven Benutzers.

### Hinweise zur Kompatibilität

- **Portable Kopien:** App und Dienst gemeinsam aktualisieren. Eine portable Kopie bis 0.34.0 kann sich ohne Administratorrechte nicht mehr mit dem neuen Dienst verbinden.
