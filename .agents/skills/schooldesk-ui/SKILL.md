---
name: schooldesk-ui
description: Ändere oder prüfe die Qt-Widgets-Oberfläche von School Desk bei Layout-, Dialog-, Icon-, Übersetzungs- und Bedienproblemen oder zur Umsetzung eines Screenshot-Entwurfs.
---

# Änderungen am echten Widget prüfen

1. Ordne den Wunsch einem konkreten Bildschirm und Zustand zu. Bei einem Screenshot bestimme Auswahl, Fenstergröße, aktivierte Steuerelemente und das sichtbare Problem. Nenne bei größeren Umbauten die zu erhaltenden Bedienwege.
2. Beginne in `main/schooldesk.cpp` bei `installSchoolDesk`. Verfolge Profile über `main/schoolprofile.cpp` bis zu den betroffenen `fixtureeditor/*.ui` und C++-Klassen. Beachte nachträgliche Layoutänderungen in `enableInspector`. Änderungen an gemeinsamen Dialogen müssen auch im separaten Fixture-Editor funktionieren.
3. Verwende Qt-Layouts, passende Größenrichtlinien und bestehende Styles. Erhalte Objektnamen, Signalverbindungen, Tastaturfokus und zugängliche Namen für Symbolschaltflächen. Prüfe die deutsche Übersetzung in `fixtureeditor/fixtureeditor_de_DE.ts`. Generierte UI-Header und QM-Dateien entstehen beim Build.
4. Nutze für Symbole `main/icons/`, `main/schoolicons.qrc` und `fixtureeditor/fixtureicons.h`. Vergleiche Strichstärken und Farben mit benachbarten SVGs bei 16 und 24 Pixeln sowie doppelter Auflösung. Prüfe Dropdown, ausgewählten Eintrag, Kontextmenü und deaktivierten Zustand. Erhalte echte Farbmuster und Gobo-Bilder.
5. Baue das Ziel `qlcplus`, bei gemeinsamem Editorcode auch `qlcplus-fixtureeditor`. Starte die Widgets-App mit `--school` in einem isolierten Testprofil ohne aktive Ausgänge. Vergleiche denselben Zustand vor und nach der Änderung, auch bei schmalem Fenster und langen deutschen Namen. Teste Tab, Esc sowie Übernehmen und Abbrechen, soweit betroffen.

Berichte den geprüften Zustand. Kennzeichne Entwürfe und echte App-Aufnahmen eindeutig. Falls keine grafische Ausführung möglich ist, benenne die noch offene Sichtprüfung.
