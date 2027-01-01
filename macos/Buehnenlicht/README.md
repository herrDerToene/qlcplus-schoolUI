# Bühnenlicht · AppKit-Simulation
macOS 13+, Xcode 15 oder neuer. Package.swift in Xcode öffnen, Ziel „My Mac“ auswählen und ⌘R drücken. Alternativ im Paketordner `swift run`. Die Simulation läuft eigenständig ohne Qt. Kein Lichtpult anschließen oder erwarten, dass „Licht aus“ reale Lampen ausschaltet.

## Rundgang
1. Schulbetrieb startet gesperrt. Flügel anklicken, Master bewegen. Die aktive Vorschau ändert ihre Helligkeit.
2. Im Projektmenü Musical laden. Der Lichtzustand bleibt bis zum nächsten Szenenaufruf erhalten. Ablauf und Audio stoppen.
3. Entsperren mit der macOS-Benutzeranmeldung. Wer das Mac-Kennwort kennt, kann bearbeiten. Die Sperre verhindert versehentliche Änderungen, sie bietet keine getrennten Benutzerrollen.
4. Bearbeiten → + Szene. Bereich, Lichtfarbe, Helligkeit, Schwenkbewegung, Dauer, lokale Audiodatei und Namen wählen. Änderungen liegen in lokalen UserDefaults. Audiodateien bleiben am ursprünglichen Ort.
5. Mit ↑ und ↓ die Reihenfolge ändern. Aufführung öffnen. Auswahl starten oder automatisch abspielen. Jeder Szenenwechsel stoppt den vorherigen Ton. Licht aus beendet die automatische Folge, laufende Musik bleibt hörbar. Ablauf & Ton stoppen lässt die Lichtszene stehen.
6. Neu starten und prüfen, dass die Bearbeitung gesperrt und die Szene gespeichert ist.

## Grenzen
Festes Fenster, schematische 2D-Vorschau, drei lokale Beispielkonfigurationen. Keine QLC+-Anbindung, Fixture-Einrichtung, Überblendungen, frei programmierbaren Bewegungskurven oder Mehrspur-Timeline. Zeiten sind relative Szenendauern. Nur für die Erprobung der Bedienung. Kein Live-Betrieb.
