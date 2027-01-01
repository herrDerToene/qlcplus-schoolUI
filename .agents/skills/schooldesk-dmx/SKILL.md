---
name: schooldesk-dmx
description: Ändere oder prüfe die School-Desk-Konsole, DMX-Fader und Bänke, Grand Master, Blackout, Universen, Input/Output, Feedback und Passthrough.
---

# DMX-Wirkung sicher prüfen

1. Verfolge die betroffene Aktion in `main/schooldesk.cpp` bis zu `ui/src/simpledeskengine.cpp` oder `engine/src/inputoutputmap.cpp`. Unterscheide lokale Faderwerte, Master und wirksame Ausgabe. Halte Universum, Startadresse und erwarteten Wert für den Test fest.
2. Verwende ein isoliertes Testprofil ohne bestehende Zuordnungen. Beginne mit simulierten Werten oder Loopback ohne Rückkopplung. Änderungen an Ein-/Ausgängen wirken sofort und können lokal gespeichert werden. Esc macht sie nicht rückgängig. Aktiviere echte Licht-, Netzwerk- oder MIDI-Ausgänge nur bei ausdrücklich beauftragten Hardwaretests.
3. Prüfe je nach Änderung die passenden Übergänge.
   - Bei zwölf Fadern pro Bank folgen auf 1–12 die Adressen 13–24. Die letzte Bank endet bei 512. Teste auch einen Universumswechsel und eine unbelegte Adresse.
   - Vergleiche bei 0, 127 und 255 Anzeige und Funktionsnamen vor dem Master. Ein Funktionsmenü setzt den ersten Wert des Bereichs. Prüfe die Rückfrage bei Wartungsfunktionen ausschließlich simuliert.
   - Prüfe Blackout ein und aus bei unveränderten Reglerwerten. Unterscheide das Setzen auf null vom Freigeben der Bank, bei dem andere aktive Werte wieder wirksam werden können.
   - Teste Eingang, Ausgang, Feedback und Passthrough einzeln. Prüfe Zuordnungen nach Speichern und erneutem Laden. Kontrolliere beim Umpatchen, dass alte Faderwerte freigegeben werden.
4. Führe `bash main/test-schooldesk.sh "$BUILD_DIR" dmx` aus. Berichte, welche Übergänge per Qt-Test, in der Oberfläche oder an echter Hardware geprüft wurden.
