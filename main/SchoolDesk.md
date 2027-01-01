# School Desk

Die Qt-Widgets-Version mit `qlcplus --school` starten. Ein vorhandenes Projekt lässt sich mit `qlcplus --school --open show.qxw` laden. Ohne `--school` öffnet sich die vollständige QLC+-Oberfläche.

## Ein- und Ausgänge konfigurieren

1. **Einstellungen → Ein- und Ausgänge** öffnen und links das Universum auswählen, das auch auf der Konsole eingestellt ist.
2. Rechts beim gewünschten Gerät die Spalte **Eingang** (Input) oder **Ausgang** (Output) aktivieren. Für die Rückmeldung an einen Controller gibt es **Feedback**. Die verfügbaren Anschlüsse hängen von den installierten QLC+-Plugins und der angeschlossenen Hardware ab.
3. Bei Bedarf das Plugin konfigurieren. **Passthrough** leitet eingehende Werte direkt an den Ausgang weiter.
4. **Schließen** und das Projekt **speichern**. Die Zuordnungen wirken sofort. QLC+ speichert sie auch als lokale Voreinstellungen. Das Schließen mit Esc macht sie nicht rückgängig.

Für einen Test das gleiche Universum und die passende DMX-Adresse auf der **Konsole** wählen. Vor dem Hochziehen des Faders den Grand Master und den Blackout-Status prüfen.

## Fixtures einrichten

Links die Geräteliste nach Universum filtern oder nach Name, Modell und DMX-Adresse durchsuchen. Rechts zeigt der Inspektor die Belegung des ausgewählten Fixtures. Ein Klick auf eine Kanalzeile öffnet genau diesen Kanal im Profileditor. **Bearbeiten** oder ein Doppelklick auf das Gerät öffnet die Zuordnung.

1. **Fixture hinzufügen → QXF importieren** öffnet eine Gerätedatei. Alternativ unter **Bibliothek** Hersteller und Modell auswählen. Bei mehreren Modi denselben Modus wie am Gerät einstellen.
2. In der Vorschau einen Kanal aufklappen, um seine Wertebereiche zu prüfen. Die Nummer links ist die Kanalposition im Modus. Bei Startadresse 11 liegt der dritte Kanal auf DMX 13.
3. Name, Universum und Startadresse festlegen. Alle Adressen müssen innerhalb eines Universums liegen und frei sein. **Freier Block** sucht im gewählten Universum den ersten passenden Platz für den ganzen Modus.
4. **Übernehmen** speichert ein importiertes oder bearbeitetes Profil in der lokalen Benutzerbibliothek. Bei gleichem Hersteller und Modell erhält die Kopie einen Nummernzusatz. Die Originaldatei und bereits eingerichtete Geräte bleiben erhalten.
5. Mit **Speichern** das QXW-Projekt sichern. Zum Übertragen auf einen zweiten Rechner auch die zugehörigen QXF-Dateien mitnehmen. **QXF exportieren …** speichert ein Profil separat.

### Eigene Profile

- **Manuell** wählen, die Kanalanzahl eingeben und optional pro Zeile einen eindeutigen Namen angeben. Ohne weitere Einstellungen entstehen Dimmerkanäle.
- **Kanäle und Modi einrichten …** öffnet den Fixture-Editor. Bei bestehenden Profilen heißt die Schaltfläche **Profil bearbeiten …**. Unter **Allgemein** Hersteller, Modell und Gerätetyp eintragen. Unter **Physisch** lassen sich unter anderem Bewegungswinkel und Leistungsaufnahme festlegen.
- Unter **Kanäle** den Kanal links auswählen. Typ, Farbe, Standardwert sowie Grob- oder Feinauflösung wählen. Für eigene Funktionsbereiche die Voreinstellung **Custom** verwenden. Bei einem leeren Kanal in die erste Tabellenzeile klicken.
- Einen Bereich auswählen und auf **Bereich teilen …** klicken. Der eingegebene Wert gehört bereits zum neuen Bereich. So entstehen bei Eingabe von 8 aus 0–255 die Bereiche 0–7 und 8–255. Beschreibungen, Unter- und Obergrenzen lassen sich in der Tabelle bearbeiten. Überschneidungen vor dem Bestätigen auflösen.
- Unter **Modi** die Kanäle in DMX-Reihenfolge zuordnen. Neu angelegte Kanäle dort explizit hinzufügen. Bei Bedarf Köpfe und Kanalbeziehungen festlegen. Unter **Aliase** können dafür vorgesehene Funktionen andere Kanäle umschalten.
- **Profil übernehmen** aktualisiert den Entwurf. Erst **Übernehmen** im Inspektor speichert die Zuordnung. Beim Verschieben oder Profilwechsel werden die bisherigen Faderwerte freigegeben.

### Wertebereiche grafisch bearbeiten

- **Klick in den Balken** legt einen Trenner an. Die Zahl über dem Mauszeiger ist der erste Wert rechts vom Trenner. Ein Klick in eine Lücke füllt den freien Abschnitt. Bei einem leeren Kanal entstehen mit einem Klick zwei Bereiche.
- **Ziehen** verschiebt die gemeinsame Grenze. Ein Wert bleibt auf jeder Seite erhalten. Die Pfeiltasten ändern die Grenze um je einen Wert. Esc während des Ziehens stellt die Ausgangsposition wieder her.
- **Rechtsklick** oder **Ctrl-Klick** auf den Trenner öffnet die Auswahl, welche der beiden Funktionen nach dem Zusammenführen erhalten bleibt. Alternativ einen Trenner anklicken und die Rückschritttaste drücken.
- Der farbige Streifen in der Tabelle ordnet jede Funktion ihrem Abschnitt zu. Namen und Grenzwerte lassen sich direkt in der Tabelle ändern. Bei Überschneidungen zuerst die Werte korrigieren. Für gleichmäßige Serien gibt es weiterhin den Zauberstab.
- Unter **Modi** bleiben die Zuordnung der Köpfe und „Wirkt auf“ verfügbar. Änderungen im Profileditor werden erst nach **Profil übernehmen** und **Übernehmen** gespeichert.

## Konsole

Die Konsole steuert die DMX-Adressen des gewählten Universums in Bänken zu je zwölf Kanälen. Auch unbelegte Adressen lassen sich regeln. Die Fader zeigen Werte von 0 bis 255 vor Anwendung des Grand Masters.

- Das Menü über dem Fader zeigt die Wertebereiche und setzt den ersten Wert der gewählten Funktion. Mit dem Fader innerhalb des Bereichs nachregeln. Die Infozeile zeigt die Beschreibung für den aktuellen Wert vor dem Grand Master.
- Bei Wartungskanälen fragt die Menüauswahl nach. Der Fader selbst wirkt direkt. Zeitangaben im Beschreibungstext lösen keinen Timer aus. Den Wert nach der gewünschten Dauer selbst zurückstellen.
- **0** setzt den Kanal auf null. **Bank freigeben** gibt die manuelle Steuerung der sichtbaren Kanäle an QLC+ zurück. Dadurch können andere aktive Werte wieder wirksam werden.
- **Full** setzt den Grand Master auf 255. Welche Kanäle er beeinflusst, hängt von den QLC+-Einstellungen ab.
- **Blackout** schaltet die globale Verdunkelung ein und aus. Die Regler behalten ihre Werte.
