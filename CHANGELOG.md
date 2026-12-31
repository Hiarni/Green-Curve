# Änderungen

Deutsch · [English](CHANGELOG.en.md)

Die Versionen bis 0.34.0 stehen nur in der [englischen Fassung](CHANGELOG.en.md).

## 0.35.0

Mehr Zuverlässigkeit und Sicherheit für den Hintergrunddienst, das Setup, die Update-Funktion und den Linux-Dienst.

### Geändert

- **Updates:** Die Update-Prüfung nutzt jetzt dieses Repo und einen eigenen Signaturschlüssel. Installationen bis 0.34.0 fragen noch beim Original nach: Für den Wechsel einmal das Setup dieser Version ausführen.

### Behoben

- **Nach einem Treiberfehler:** Anwenden und Zurücksetzen funktionieren wieder, wenn die automatische Wiederherstellung gescheitert ist.
- **Lüfter nach fehlgeschlagenem Anwenden:** Nimmt der Treiber den Lüfter nicht zurück, läuft er mit 100 % statt mit der letzten Handdrehzahl, und die Meldung sagt es.
- **Lüfter nach abgelehntem Anwenden:** Eine laufende Lüfterkurve regelt weiter.
- **Mehrere Grafikkarten:** Nach dem Umschalten gelten die Kurvenpunkte und Grenzen der gewählten Karte, und ein wartender Reset geht nicht mehr verloren.
- **Anwenden:** Kein Fehler mehr, wenn der Treiber die Kurve nur Punkt für Punkt angenommen hat.
- **Geteilte Profile:** Ein Profil zu veröffentlichen kostet beim nächsten Dienststart nicht mehr alle geteilten Profile.
- **Profile:** Beim Speichern bleiben sehr große Abschnitte anderer Profile vollständig, und ein Sperrpunkt außerhalb der Kurve wird abgelehnt statt verschoben.
- **Fenster:** Es zeigt beim Öffnen aus dem Infobereich den aktuellen Zustand der Karte und nennt einen nicht passenden Dienst, statt zu warten.
- **Setup:** Es wartet auf ein belegtes Programm oder bricht sauber ab, und ein Doppelklick startet es nicht mehr ungesehen.
- **Update aus der App:** Für ein gescheitertes Update gesicherte Einstellungen kommen später nicht mehr zurück, eine misslungene Wiederherstellung wird gemeldet, und Installieren friert das Fenster nicht mehr ein.
- **Update-Prüfung:** Sie funktioniert ohne TLS 1.3, wiederholt gescheiterte Downloads bald, und eine portable Kopie aktualisiert keine getrennte Installation mehr.
- **Sicherungen:** Sicherungsprogramme lassen Konfiguration und exportierte Profile nicht mehr aus.
- **Startprofil unter Linux:** Erfasste und importierte Profile gelten auch beim Start.
- **Linux-Dienst:** Ein Programm, das sich ständig neu verbindet, flutet das Protokoll nicht mehr und verursacht keine 100 % CPU mehr, und eine unlesbare Zustandsdatei wird aufgehoben statt gelöscht.
- **Entfernen unter Linux:** Es meldet, was übrig bleibt, und eine Neuinstallation startet auch nach mehreren Abstürzen.

### Sicherheit

- **Verbindung zum Dienst:** Programme, die mit dem Hintergrunddienst sprechen, bekommen nur die nötigen Rechte, und andere Konten können ihn nicht aufhalten.
- **Dateien in Benutzerordnern:** Der Hintergrunddienst ändert sie nur mit den Rechten des jeweiligen Benutzers.
- **Mehrere angemeldete Benutzer:** Eine Anmeldung im Hintergrund ersetzt nicht mehr das wartende Profil des aktiven Benutzers.

### Hinweise zur Kompatibilität

Konfiguration und Profile bleiben kompatibel. App und Dienst gemeinsam aktualisieren: Eine portable Kopie bis 0.34.0 kann sich ohne Administratorrechte nicht mehr mit dem neuen Dienst verbinden.

### Downloads und Prüfung

- **Windows:** Das Setup ausführen oder `.7z` als portable Kopie nutzen.
- **Linux:** Das Paket der eigenen Distribution installieren oder `.tar.xz` entpacken und `greencurve-setup.sh` starten.
- **Prüfung:** Mit den `.sha256`-Dateien vergleichen. Das Release ist lokal gebaut, ohne Herkunftsnachweis; die rpm-Pakete sind nicht signiert.

**Alle Änderungen:** [0.34.0...0.35.0](https://github.com/Hiarni/Green-Curve/compare/0.34.0...0.35.0)
