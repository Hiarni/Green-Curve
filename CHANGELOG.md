# Änderungen

Deutsch · [English](CHANGELOG.en.md)

Die Versionen bis 0.34.0 stehen nur in der [englischen Fassung](CHANGELOG.en.md).

## 1.0.0

Green Curve spricht jetzt Deutsch und Englisch, hat eine aufgeräumte Oberfläche und fängt Störungen zuverlässig ab.

- **Deutsch und Englisch:** Die Sprache lässt sich im Fenster umschalten. Setup und Linux-Terminal folgen dem System.
- **Aufgeräumtes Fenster:** Profile und Startverhalten stehen in eigenen Gruppen, der Knopf zum Anwenden fällt auf, und das Setup zeigt das Logo.
- **Kurve mit der Maus:** Zeigen nennt die Werte, ein Klick springt in die Tabelle, Ziehen ändert den Takt. Eine dünne Linie zeigt den Standard der Karte.
- **Rückgängig:** Ein Knopf und Strg+Z nehmen Eingaben zurück.
- **Kleiner Verlauf:** Temperatur, Takt und Leistung der letzten fünf Minuten stehen im Diagramm.
- **Profilnamen:** Aus „Platz 2“ wird zum Beispiel „Leise“, auch im Infobereich und bei der Automatik.
- **Einstellungen behalten?** Nach dem Übernehmen fragt Green Curve, ob alles läuft. Ohne Antwort gelten nach 20 Sekunden wieder die alten Werte.
- **Neue Grafikkarten:** Unbekannte Karten bekommen eine Prüfliste, einen vorsichtigen Schreibtest und einen Bericht. Eine signierte Liste kann neue Karten auch ohne neue Version freischalten.
- **Lüfter und Anwenden:** Scheitert etwas, kommen die vorherigen Werte zurück, und der Lüfter läuft geregelt oder mit 100 % weiter.
- **Updates:** Sie werden auch gefunden, wenn die letzte Version lange zurückliegt.

<details>
<summary><picture><img align="absmiddle" src="https://cdn.jsdelivr.net/gh/Hiarni/Green-Curve@main/docs/badges/fix-de-206.svg" alt="206 Fehlerbehebungen – Liste anzeigen"></picture></summary>

<br>

| Bereich | Was jetzt besser ist |
|:--|:--|
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Der Wechsel von einem festen Lüfterwert auf einen anderen meldet keinen Fehler mehr und springt nicht zurück |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Bei festem Lüfterwert bleibt die angezeigte Temperatur aktuell |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Die eingestellte Kurven-Hysterese gilt jetzt immer |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Fest 0 % bleibt 0 % und wird nicht mehr zu 50 % |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Der Kurvendialog behält Abfrageintervall, Punkte und geleerte Felder richtig |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Der Kurvendialog fragt nach, wenn sich die Kurve inzwischen geändert hat |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Auch eine Änderung um ein oder zwei Prozent wird geschrieben |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Nimmt ein Lüfter die Drehzahl nicht an, geht auch er zurück auf Automatik |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Nimmt der Treiber den Lüfter nicht zurück, wird es wiederholt, bis er sicher läuft |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Lehnt ein Lüfter die volle Drehzahl ab, laufen die übrigen trotzdem auf 100 % |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Ein stehengebliebener Lüfter bleibt beim Treiber, bis man selbst neu anwendet |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Reset setzt den Lüfter auf 100 %, wenn der Treiber ihn nicht zurücknimmt |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Bei zwei Karten gehört ein offener Lüfter fest zu seiner Karte, auch nach einem Absturz |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Reset auf einer Karte ohne Lüfter klappt auch, nachdem die andere Karte abgezogen wurde |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Nach einem Lüfterstillstand bleiben die 100 % auch bei automatischen Profilwechseln bestehen |
| <picture><img src="https://img.shields.io/badge/L%C3%BCfter-0EA5E9?style=flat-square" alt="Lüfter"></picture> | Ein stillstehender Lüfter bleibt bis zum nächsten PC-Neustart gemerkt, auch wenn der Dienst neu startet |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Nach dem Wechsel auf eine andere Karte gilt diese nicht mehr als entfernt |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Bei zwei Karten landen Einstellungen nach Wechsel, Entfernen oder Anmelden nicht mehr auf der falschen |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Bei zwei gleichen Karten merkt sich das Programm wieder die richtige |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Nach dem Wechsel auf eine Karte ohne Lüfter funktionieren Anwenden und Zurücksetzen |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Startet der Treiber langsam, wird die Karte später vollständig erkannt |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Eine Pascal-Karte bekommt auch bei einem Treiberfehler den richtigen Taktmaßstab |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Karten in ungewöhnlichen Steckplätzen großer Rechner werden vollständig erkannt |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Name und Zusatztakte stammen nie mehr von der vorigen Karte |
| <picture><img src="https://img.shields.io/badge/Grafikkarten-10B981?style=flat-square" alt="Grafikkarten"></picture> | Reset prüft die gewählte Karte auch nach der Rückfrage |
| <picture><img src="https://img.shields.io/badge/Kurve-22C55E?style=flat-square" alt="Kurve"></picture> | Meldungen nennen den Takt, bei dem ein übernommener Punkt wirklich landet |
| <picture><img src="https://img.shields.io/badge/Kurve-22C55E?style=flat-square" alt="Kurve"></picture> | Der Hinweis zum Takt-Pin nennt auch seine untere Grenze |
| <picture><img src="https://img.shields.io/badge/Kurve-22C55E?style=flat-square" alt="Kurve"></picture> | Vorgeschlagene Takte werden geprüft, bevor sie angeboten werden |
| <picture><img src="https://img.shields.io/badge/Kurve-22C55E?style=flat-square" alt="Kurve"></picture> | Ein in der Kurve gespeicherter GPU-Offset wird nicht mehr doppelt gerechnet |
| <picture><img src="https://img.shields.io/badge/Kurve-22C55E?style=flat-square" alt="Kurve"></picture> | Der Punkt direkt vor der Sperre lässt sich wieder automatisch anpassen |
| <picture><img src="https://img.shields.io/badge/Kurve-22C55E?style=flat-square" alt="Kurve"></picture> | Hinweise zu nicht anpassbaren Punkten geben den passenden Rat |
| <picture><img src="https://img.shields.io/badge/Kurve-22C55E?style=flat-square" alt="Kurve"></picture> | Nach geprüfter Kurve mit GPU-Offset in Bruchteilen wird eine alte Taktgrenze wieder gelöst |
| <picture><img src="https://img.shields.io/badge/Kurve-22C55E?style=flat-square" alt="Kurve"></picture> | Ein Profil ohne eigene Kurve löst die alte Kurve wieder |
| <picture><img src="https://img.shields.io/badge/Kurve-22C55E?style=flat-square" alt="Kurve"></picture> | Eine Sperre aufzuheben löscht keine eingetippten Kurvenpunkte mehr |
| <picture><img src="https://img.shields.io/badge/Kurve-22C55E?style=flat-square" alt="Kurve"></picture> | Ein leeres Feld „Ohne erste“ wird gemeldet statt als alte Zahl verwendet |
| <picture><img src="https://img.shields.io/badge/Kurve-22C55E?style=flat-square" alt="Kurve"></picture> | Eine umgesetzte Sperre nimmt den alten Takt nicht mehr mit |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Ist der Dienst nicht erreichbar, steht sofort da, dass nichts geändert wurde |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Eine verspätete Anmeldung überschreibt keine neueren Einstellungen mehr |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Antworten des Dienstes gehen beim Trennen der Verbindung nicht mehr verloren |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Nach Zurücksetzen kommt ein alter SYS- oder Video-Taktversatz nicht mehr zurück |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Die Nachkorrektur der Kurve hört nicht mehr zu früh auf |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Eine zurückbehaltene Taktgrenze bleibt, bis sie wirklich aufgehoben werden darf |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Zurücksetzen stellt die Kurve auch auf älteren Karten ohne eigenen Versatz-Schalter zurück |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Scheitert ein Anwenden, gehen auch XBAR-, SYS- und Video-Takte auf Standard zurück |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Eine feste Taktsperre übersteht reine Speicheränderungen und die Nachkorrektur |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Kleine Abweichungen der Leistungsgrenze werden mit zurückgesetzt |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Eingaben während eines laufenden Anwendens bleiben erhalten |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Beim Beenden wird ein bestätigtes Anwenden oder Zurücksetzen noch ausgeführt |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Ein offenes Ergebnisfenster hält das nächste Zurücksetzen nicht mehr auf |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Scheitert ein Zurücksetzen beim Beenden, erscheint ein Hinweis |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Enter löst in Rückfragen den Knopf aus, auf dem der Fokus steht |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Ein bestätigter Reset oder ein Anwenden geht nicht mehr still verloren |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Eine Ablehnung gilt nicht mehr als Verbindungsabbruch, ein unbekannter Ausgang heißt auch so |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Reset setzt auch XBAR, MSVDD, SYS und VIDEO sicher zurück |
| <picture><img src="https://img.shields.io/badge/Anwenden-F59E0B?style=flat-square" alt="Anwenden"></picture> | Schließen während eines Vorgangs nimmt keine offene Frage mehr mit, Meldungen erscheinen nacheinander |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Speichern weist auch nach anderen Änderungen auf eine fremde Kurve hin, die nicht im Profil steht |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Kein falscher Hinweis auf eine fremde Kurve bei Kommawerten |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Eine gerade nicht lesbare Einstellungsdatei wird nie mehr durch eine leere ersetzt |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | „Für alle Benutzer“ gibt genau das gespeicherte Profil weiter und meldet einen halben Vorgang |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Der Editor zeigt laufende Werte für alles, was ein Profil offen lässt |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Eine unzulässige Leistungsgrenze wird nicht mehr gespeichert, das Profil bleibt ladbar |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Das Startprofil bleibt zugeordnet, wenn die Einstellungen kurz nicht lesbar sind |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Profile mit fester Taktsperre werden unter Windows nicht mehr zu Unrecht abgelehnt |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Die Suche nach dem nächsten möglichen Takt beachtet den untersten festen Bereich der Karte |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Ein Profilwechsel im Hintergrund verwirft keinen ungespeicherten Entwurf mehr |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Der Import nennt Profile, die er nicht lesen konnte |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Import und Export kommen mit langen Pfaden und Umlauten zurecht |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Ein ungespeicherter Entwurf wird immer auf seinem eigenen Platz gespeichert |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Der Import fragt bei alten Dateien nach der Speichereinheit, wenn sie unklar ist |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Exportierte alte Profile enthalten genau das, was das Programm anwendet |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Eine beschädigte Profildatei nennt den wahren Fehler |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Eine geänderte Sperre an einem geteilten Profil wird übernommen statt verworfen |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Das Anmeldeprofil kommt auch dann, wenn die Einstellungen kurz gesperrt waren |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Erneutes Teilen verliert das bisher geteilte Profil nicht mehr, wenn etwas schiefgeht |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Löschen und Speichern sagen, was mit der geteilten Kopie passiert |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Ein entferntes geteiltes Profil taucht nicht Stunden nach der Anmeldung wieder auf |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Speichern klappt auch, wenn ein anderes Werkzeug die Leistungsgrenze außerhalb des erlaubten Bereichs gesetzt hat |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Der Hinweis auf eine ältere gemeinsame Kopie erscheint nur noch, wenn sich wirklich etwas unterscheidet |
| <picture><img src="https://img.shields.io/badge/Profile-8B5CF6?style=flat-square" alt="Profile"></picture> | Ein im Fenster geladenes freigegebenes Profil verdrängt kein anderes mehr, das neben der Uhr oder automatisch gewählt wird |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Lange Wartezeiten vor dem Umschalten laufen jetzt wirklich ab |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Beim Ausschalten während eines Wechsels kommt das Standardprofil trotzdem zurück |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Der Schalter im Infobereich überschreibt keine anderswo geänderten Regeln mehr |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Maximierte Fenster gelten nicht mehr als Vollbild |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Tastenkürzel lassen sich im Dialog neu belegen und tauschen, doppelte werden abgelehnt |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Ein leeres Profil hält die Umschaltung nicht mehr an |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Ausgeschaltete Regeln behalten ihr Suchmuster |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Der Dialog lässt sich mit der Tabulatortaste bedienen |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Aus- und Einschalten der Automatik verwirft eine aufgeschobene Auswahl |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Die Rückkehr zum Standardprofil geht nicht mehr verloren, wenn ein leerer Platz gewählt wurde |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Esc schließt zuerst die offene Auswahlliste, nicht den ganzen Dialog |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Tastenkürzel bleiben aus, solange der Dialog offen ist |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Nach einem Lüfterstillstand ersetzt ein automatischer Profilwechsel wieder alle übrigen Werte |
| <picture><img src="https://img.shields.io/badge/Automatik-6366F1?style=flat-square" alt="Automatik"></picture> | Anwenden oder Zurücksetzen im Fenster pausiert den automatischen Profilwechsel, statt gleich wieder überschrieben zu werden |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Ein zweiter Start ohne Adminrechte holt das offene Fenster nach vorn oder sagt, warum nicht |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Der Autostart funktioniert auch mit Umlauten im Namen oder Pfad |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Eine kurz gesperrte Einstellungsdatei schaltet den Autostart nicht mehr ab |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Ein zweiter Programmstart holt das offene Fenster nach vorn |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Der Autostart bleibt bestehen, wenn die Einstellungen gerade nicht lesbar sind |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Das Tray-Symbol kommt nach einem Neustart des Explorers auch mit Adminrechten wieder |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Das Fenster öffnet sich bei einer Taskleiste oben oder links wieder an derselben Stelle |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Fenster und Schriften passen bei verschieden skalierten Monitoren |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Dialoge behalten nach einem Wechsel der Skalierung ihre Schriften |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Der Hinweis „läuft bereits als Administrator“ passt zum dunklen Design |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Ein verspätet gelesenes Startprofil überschreibt keine neueren Eingaben |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Nach einem Tausch der Grafikkarte fragt Green Curve, bevor Profile der alten Karte von selbst laden |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Das Standardprofil für alle Konten gilt auch bei automatischer Anmeldung in einem Konto, das Green Curve nie geöffnet hat |
| <picture><img src="https://img.shields.io/badge/Start-EC4899?style=flat-square" alt="Start"></picture> | Ein Kartentausch wird auch mit sehr alten Einstellungen erkannt |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Hängt der Treiber beim Lesen oder beim Beenden, bleibt der Dienst nicht mehr hängen |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Anwenden während einer Treiber-Wiederherstellung beendet den Dienst nicht mehr |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Eine nicht erreichbare Datei im Benutzerordner blockiert den Dienst nicht mehr |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Hängt der Grafiktreiber beim Start oder beim Beenden, erholt sich der Dienst bzw. beendet sich trotzdem |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Ein beendeter Dienst bleibt beendet, auch wenn gerade ein Neustart lief |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Standby während der Lüfterregelung löst keinen Neustart des Dienstes mehr aus |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Nach einem Treiberupdate ohne aktives Profil nutzt der Dienst gleich den neuen Treiber |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Lüfterwerte über 100 % machen die Anzeige nicht mehr unbrauchbar |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Einstellungen kommen nach dem Standby auch zurück, wenn der PC während einer Wiederherstellung schlafen ging |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Eine Anmeldung während eines Dienstneustarts geht nicht mehr verloren |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Eine kurz blockierte Profildatei gilt nicht mehr als „kein Profil“ |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Ein beim Start hängender Treiber wird erkannt und der Dienst startet neu |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Bei mehreren Anmeldungen kurz nacheinander gilt die neueste |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Ein nicht erreichbarer Benutzerordner bremst nicht mehr jede Anfrage |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Nach einem Kartenwechsel wird wieder automatisch wiederhergestellt, und Fehler dabei werden richtig gemeldet |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Eine wieder angesteckte Karte gilt nicht mehr als entfernt |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Ein nicht erreichbarer Benutzerordner bremst die Anzeige nicht mehr bei jeder Abfrage |
| <picture><img src="https://img.shields.io/badge/Dienst-14B8A6?style=flat-square" alt="Dienst"></picture> | Startet der Dienst nicht, nennt das Protokoll den echten Fehler |
| <picture><img src="https://img.shields.io/badge/Einstellungen-64748B?style=flat-square" alt="Einstellungen"></picture> | Der Schalter `--config` gilt für Lesen und Schreiben, `--apply-config --save-config` speichert das Angewendete |
| <picture><img src="https://img.shields.io/badge/Einstellungen-64748B?style=flat-square" alt="Einstellungen"></picture> | Eine kurz nicht lesbare Datei löscht keine anderen Profil-Einstellungen mehr |
| <picture><img src="https://img.shields.io/badge/Einstellungen-64748B?style=flat-square" alt="Einstellungen"></picture> | Ein umgeleiteter Einstellungsordner wird klar gemeldet statt als Erfolg |
| <picture><img src="https://img.shields.io/badge/Einstellungen-64748B?style=flat-square" alt="Einstellungen"></picture> | Dateien mit UTF-8-Kennung am Anfang werden richtig gelesen und gespeichert |
| <picture><img src="https://img.shields.io/badge/Einstellungen-64748B?style=flat-square" alt="Einstellungen"></picture> | Einzelne Einstellungen werden in einem Schritt gespeichert, ein Absturz kostet keine Profile |
| <picture><img src="https://img.shields.io/badge/Einstellungen-64748B?style=flat-square" alt="Einstellungen"></picture> | Umlaute in der Einstellungsdatei verhindern das Speichern nicht mehr |
| <picture><img src="https://img.shields.io/badge/Sensoren-06B6D4?style=flat-square" alt="Sensoren"></picture> | Gespeicherte Berichte enthalten aktuelle Sensorwerte, auch nach einem Kartenwechsel |
| <picture><img src="https://img.shields.io/badge/Sensoren-06B6D4?style=flat-square" alt="Sensoren"></picture> | Das Tray-Symbol erkennt auch Offsets aus dem Dialog „Advanced“ |
| <picture><img src="https://img.shields.io/badge/Sensoren-06B6D4?style=flat-square" alt="Sensoren"></picture> | Nach einem Messfehler bleibt kein alter Takt stehen |
| <picture><img src="https://img.shields.io/badge/Berichte-64748B?style=flat-square" alt="Berichte"></picture> | Berichte auf langsame Laufwerke halten den Dienst nicht mehr auf |
| <picture><img src="https://img.shields.io/badge/Berichte-64748B?style=flat-square" alt="Berichte"></picture> | Ein Bericht in einen langsamen Ordner hält andere Fenster nicht mehr auf |
| <picture><img src="https://img.shields.io/badge/Berichte-64748B?style=flat-square" alt="Berichte"></picture> | Der Selbsttest bewertet Pascal- und Turing-Karten richtig |
| <picture><img src="https://img.shields.io/badge/Protokoll-64748B?style=flat-square" alt="Protokoll"></picture> | Ein abgeschaltetes Protokoll bleibt nach einem Lesefehler aus |
| <picture><img src="https://img.shields.io/badge/Protokoll-64748B?style=flat-square" alt="Protokoll"></picture> | Ein Absturz schreibt keine Benutzerordner mehr ins Protokoll |
| <picture><img src="https://img.shields.io/badge/Protokoll-64748B?style=flat-square" alt="Protokoll"></picture> | Ein Absturz der Terminal-Oberfläche hinterlässt einen Bericht |
| <picture><img src="https://img.shields.io/badge/Kommandozeile-475569?style=flat-square" alt="Kommandozeile"></picture> | Unbekannte Schalter werden gemeldet statt übergangen |
| <picture><img src="https://img.shields.io/badge/Kommandozeile-475569?style=flat-square" alt="Kommandozeile"></picture> | Umlaute in Pfaden erscheinen in der Konsole richtig |
| <picture><img src="https://img.shields.io/badge/Kommandozeile-475569?style=flat-square" alt="Kommandozeile"></picture> | Ein leerer Platz wird abgelehnt statt durch ein anderes Profil ersetzt |
| <picture><img src="https://img.shields.io/badge/Kommandozeile-475569?style=flat-square" alt="Kommandozeile"></picture> | Widersprüchliche oder wirkungslose Angaben werden abgelehnt |
| <picture><img src="https://img.shields.io/badge/Kommandozeile-475569?style=flat-square" alt="Kommandozeile"></picture> | GPU-Offset und ausgenommene Kurvenpunkte löschen sich nicht mehr gegenseitig |
| <picture><img src="https://img.shields.io/badge/Kommandozeile-475569?style=flat-square" alt="Kommandozeile"></picture> | „--reset“ zusammen mit einzelnen Werten setzt auch die Leistungsgrenze zurück |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Das Setup kommt auch durch, wenn Windows den Dienst zwischendurch neu startet |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Das Setup versucht das Ersetzen erneut, wenn der Dienst sich gerade beendet hat |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Der Autostart folgt einem geänderten Installationsordner |
| <picture><img src="https://img.shields.io/badge/Setup-D946EF?style=flat-square" alt="Setup"></picture> | Übrig gebliebene Setup-Ordner werden entfernt |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Nach einem gescheiterten Update wird eine fällige Wiederherstellung nachgeholt |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Ein Update merkt sich nur wirklich angewendete Einstellungen, keine bloß angehakte Taktsperre |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Ein gescheitertes Update wird gemeldet und nennt den Grund |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Das Setup prüft sich selbst, bevor Fenster geschlossen werden, und öffnet sie danach wieder |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Ein Stromausfall mitten im Update hinterlässt keine gemischte Installation mehr |
| <picture><img src="https://img.shields.io/badge/Updates-3B82F6?style=flat-square" alt="Updates"></picture> | Updates werden auch dann gefunden, wenn die letzte Version länger als 30 Tage zurückliegt |
| <picture><img src="https://img.shields.io/badge/Oberfl%C3%A4che-22C55E?style=flat-square" alt="Oberfläche"></picture> | Auswahllisten sind dunkel wie der Rest, Eingabefelder haben einen Rahmen, die Texte sitzen mittig |
| <picture><img src="https://img.shields.io/badge/Oberfl%C3%A4che-22C55E?style=flat-square" alt="Oberfläche"></picture> | Die Zahlen an der Kurve sind größer, ein hohes Fenster gibt der Kurve mehr Platz |
| <picture><img src="https://img.shields.io/badge/Sicherheit-EF4444?style=flat-square" alt="Sicherheit"></picture> | Zurücksetzen beachtet die Vorgabe des Administrators zur GPU-Wahl |
| <picture><img src="https://img.shields.io/badge/Sicherheit-EF4444?style=flat-square" alt="Sicherheit"></picture> | Die Prüfung geschützter Ordner erkennt auch zugeordnete Laufwerke und Adminkonten ohne Freigabe |
| <picture><img src="https://img.shields.io/badge/Sicherheit-EF4444?style=flat-square" alt="Sicherheit"></picture> | Der angezeigte Befehl zum Schützen eines Ordners behebt das Problem jetzt wirklich |
| <picture><img src="https://img.shields.io/badge/Sicherheit-EF4444?style=flat-square" alt="Sicherheit"></picture> | Die Startaufgabe wird ohne Zwischendatei angelegt |
| <picture><img src="https://img.shields.io/badge/Sicherheit-EF4444?style=flat-square" alt="Sicherheit"></picture> | Steuerzeichen in fremden Profilnamen erreichen das Terminal nicht |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Der GPU-Versatz wirkt nach dem Aufheben einer Sperre nicht mehr doppelt |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Ein Anwenden mit Zurücksetzen wird nicht mehr wegen der alten Kurve abgelehnt |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Ist die Karte nach dem Aufwachen noch nicht bereit, bleibt das automatische Wiederherstellen aktiv |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Ein abgelehntes Anwenden löscht die gespeicherten Einstellungen nicht mehr |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Ein offener Fehler auf einer Karte geht durch eine zweite Karte nicht verloren |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Zwei Fenster für verschiedene Karten stören sich nicht mehr |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Nach einem abgelehnten Anwenden bleibt der Lüfter bei seinem bisherigen Besitzer |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Ein Profilwechsel setzt zusätzliche Takt-Offsets des alten Profils zurück |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Schlägt ein Anwenden fehl, wird auch der neue GPU-Offset zurückgenommen |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Karten ohne Taktgrenze stellen nach einem Fehler die alten Werte wieder her |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Eine getauschte Karte wird auch nach einer Statusabfrage erkannt |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Ein Profil ohne Leistungsgrenze lässt die Grenze der Karte in Ruhe |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Nach einem Fehler werden Takt-Offsets auch auf Karten ohne Taktsperre zurückgenommen |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Exakt gespeicherte Profile lassen sich im Terminal bearbeiten und speichern |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Eine ungültige Lüfterkurve wird gemeldet statt still ersetzt |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Einstellungsdateien im UTF-16-Format bleiben beim Speichern erhalten |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Speichern in eine andere Datei ändert das Startprofil nicht mehr |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Speichern mit sudo lässt die Datei dem Benutzer |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Alt-Tasten verschlucken keine Eingabe mehr |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Eine Sperre im Terminal löscht keine übernommenen Kurvenpunkte mehr |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Alt+Pfeil beendet das Programm nicht mehr |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Mit sudo angelegte Einstellungsordner gehören dem Benutzer |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Kleine und breite Fenster zeigen alle Kurvenpunkte, Profile und Hinweise |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Die erzeugte Dienstdatei verträgt Sonderzeichen im Pfad |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Keine falsche Meldung „HARDWARE OVERRIDDEN“ bei ausgenommenen Punkten, kälterer Karte oder genauem Leistungslimit |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Die Terminal-Oberfläche zeigt, welcher Wert wirklich geschrieben wird |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Speichern klappt auch in Ordnern, die man betreten, aber nicht auflisten darf |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Nimmt der Treiber den Lüfter nicht zurück, versucht es der Dienst weiter, bis er sicher läuft |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | War die Grafikkarte beim Start noch nicht bereit, kommen die Starteinstellungen, sobald sie es ist |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Ein kurzer Lesefehler nach einem Absturz lässt den Lüfter nicht mehr unbemerkt stehen |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Eine nicht lesbare Starteinstellung wird so genannt statt als „keine“ angezeigt |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Scheitert eine Änderung, bleibt die Taktgrenze bis zum Ende der Rücknahme bestehen |
| <picture><img src="https://img.shields.io/badge/Linux-E5A00D?style=flat-square" alt="Linux"></picture> | Starteinstellungen mit eigenem Takt-Offset kommen auch dann, wenn die Karte erst später bereit ist |
| <picture><img src="https://img.shields.io/badge/Linux--Pakete-B45309?style=flat-square" alt="Linux-Pakete"></picture> | Das fertige Arch-Paket entpackt wieder den richtigen Ordner |
| <picture><img src="https://img.shields.io/badge/Linux--Pakete-B45309?style=flat-square" alt="Linux-Pakete"></picture> | Paket und Setup-Skript überdecken sich nicht mehr, ein Hinweis nennt den Umstieg |
| <picture><img src="https://img.shields.io/badge/Linux--Pakete-B45309?style=flat-square" alt="Linux-Pakete"></picture> | „apt purge“ entfernt auch die Einstellungen, eine Neuinstallation richtet die Gruppe wieder ein |
| <picture><img src="https://img.shields.io/badge/Linux--Pakete-B45309?style=flat-square" alt="Linux-Pakete"></picture> | Ein mit GREENCURVE_USER genanntes Konto wird genommen oder gar keines |
| <picture><img src="https://img.shields.io/badge/Linux--Pakete-B45309?style=flat-square" alt="Linux-Pakete"></picture> | Die Deinstallation löscht nichts, solange der Dienst noch läuft |
| <picture><img src="https://img.shields.io/badge/Linux--Pakete-B45309?style=flat-square" alt="Linux-Pakete"></picture> | Der Starter des Setup-Skripts hat wieder ein Symbol |
| <picture><img src="https://img.shields.io/badge/Linux--Pakete-B45309?style=flat-square" alt="Linux-Pakete"></picture> | Der Wechsel vom Setup-Skript zum Paket nennt auch den Dienst für den Standby |
| <picture><img src="https://img.shields.io/badge/Linux--Pakete-B45309?style=flat-square" alt="Linux-Pakete"></picture> | Update und Entfernen sagen, was wirklich läuft und was auf der Karte bleibt |
| <picture><img src="https://img.shields.io/badge/Linux--Pakete-B45309?style=flat-square" alt="Linux-Pakete"></picture> | „--service-remove“ rührt eine Paket-Installation nicht mehr an |
| <picture><img src="https://img.shields.io/badge/Linux--Pakete-B45309?style=flat-square" alt="Linux-Pakete"></picture> | Eine angepasste oder gesperrte Dienstdatei gilt nicht mehr als fremde Installation |

</details>

### Hinweise zur Kompatibilität

- Konfiguration und Profile bleiben kompatibel. App und Dienst gemeinsam aktualisieren.
- Beim Import eines Profils ohne Herkunftsangabe wird nach der Einheit des Speichertakts gefragt.
- **Linux:** `--save-config` mit eigenem `--config` ändert kein Startprofil mehr; dafür `--startup-profile N` angeben.
- **Linux:** Paket und Setup-Skript nicht zusammen verwenden. Die Installation per Skript einmal entfernen, die Einstellungen bleiben.

### Downloads und Prüfung

- **Windows:** Das Setup ausführen oder `.7z` als portable Kopie nutzen.
- **Linux:** Das Paket der eigenen Distribution installieren oder `.tar.xz` entpacken und `greencurve-setup.sh` starten.
- **Prüfung:** Mit den `.sha256`-Dateien vergleichen. Das Release ist lokal gebaut, ohne Herkunftsnachweis; die rpm-Pakete sind nicht signiert.

**Alle Änderungen:** [0.35.0...1.0.0](https://github.com/Hiarni/Green-Curve/compare/0.35.0...1.0.0)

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
| <picture><img src="https://img.shields.io/badge/Anleitung-64748B?style=flat-square" alt="Anleitung"></picture> | Die Anleitung liegt Archiven und Paketen auf Deutsch und Englisch bei |

</details>

### Hinweise zur Kompatibilität

Konfiguration und Profile bleiben kompatibel. App und Dienst gemeinsam aktualisieren: Eine portable Kopie bis 0.34.0 kann sich ohne Administratorrechte nicht mehr mit dem neuen Dienst verbinden.

### Downloads und Prüfung

- **Windows:** Das Setup ausführen oder `.7z` als portable Kopie nutzen.
- **Linux:** Das Paket der eigenen Distribution installieren oder `.tar.xz` entpacken und `greencurve-setup.sh` starten.
- **Prüfung:** Mit den `.sha256`-Dateien vergleichen. Das Release ist lokal gebaut, ohne Herkunftsnachweis; die rpm-Pakete sind nicht signiert.

**Alle Änderungen:** [0.34.0...0.35.0](https://github.com/Hiarni/Green-Curve/compare/0.34.0...0.35.0)
