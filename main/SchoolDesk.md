# School Desk

Die Qt-Widgets-Version mit `qlcplus --school` starten. Ein vorhandenes Projekt lässt sich mit `qlcplus --school --open show.qxw` laden. Ohne `--school` öffnet sich die vollständige QLC+-Oberfläche.

## Ein- und Ausgänge konfigurieren

1. **Einstellungen → Ein- und Ausgänge** öffnen und links das Universum auswählen, das auch auf der Konsole eingestellt ist.
2. Rechts beim gewünschten Gerät die Spalte **Eingang** (Input) oder **Ausgang** (Output) aktivieren. Für die Rückmeldung an einen Controller gibt es **Feedback**. Die verfügbaren Anschlüsse hängen von den installierten QLC+-Plugins und der angeschlossenen Hardware ab.
3. Bei Bedarf das Plugin konfigurieren. **Passthrough** leitet eingehende Werte direkt an den Ausgang weiter.
4. **Schließen** und das Projekt **speichern**. Die Zuordnungen wirken sofort. QLC+ speichert sie auch als lokale Voreinstellungen. Das Schließen mit Esc macht sie nicht rückgängig.

Für einen Test das gleiche Universum und die passende DMX-Adresse auf der **Konsole** wählen. Vor dem Hochziehen des Faders den Grand Master und den Blackout-Status prüfen.

## Fixtures einrichten

1. **Fixture hinzufügen** wählen und einen Namen eingeben.
2. Unter **Bibliothek** Hersteller, Modell und Modus auswählen. Unter **Manuell** die Anzahl der Dimmerkanäle angeben. Optional pro Zeile einen eindeutigen Kanalnamen eintragen.
3. Universum und Startadresse prüfen. Die Anzeige zählt ab 1. Alle Kanäle müssen innerhalb eines Universums liegen und frei sein.
4. Mit **Übernehmen** bestätigen. Ein Doppelklick auf eine Zeile öffnet die Bearbeitung. Beim Verschieben oder Profilwechsel werden die bisherigen Faderwerte des Fixtures freigegeben.
5. Mit **Speichern** das QXW-Projekt sichern.

Manuelle Kanäle sind 8-Bit-Intensitätskanäle. Für spezielle Funktionen wie Pan, Tilt oder Strobe ein passendes Bibliotheksprofil verwenden. Eigene Profile mit Kanalnamen erscheinen unter **School Desk** in der Bibliothek. Änderungen der Kanalnamen erzeugen eine neue Profilversion, damit andere Fixtures unverändert bleiben. Beim Übertragen auf einen anderen Rechner auch die zugehörigen QXF-Dateien aus dem QLC+-Benutzerordner für Fixtures mitnehmen.

## Konsole

Die Konsole steuert die DMX-Adressen des gewählten Universums in Bänken zu je zwölf Kanälen. Auch unbelegte Adressen lassen sich regeln. Die Fader zeigen Werte von 0 bis 255 vor Anwendung des Grand Masters.

- **0** setzt den Kanal auf null. **Bank freigeben** gibt die manuelle Steuerung der sichtbaren Kanäle an QLC+ zurück. Dadurch können andere aktive Werte wieder wirksam werden.
- **Full** setzt den Grand Master auf 255. Welche Kanäle er beeinflusst, hängt von den QLC+-Einstellungen ab.
- **Blackout** schaltet die globale Verdunkelung ein und aus. Die Regler behalten ihre Werte.
