---
name: schooldesk-fixtures
description: Bearbeite oder teste School-Desk-Fixtures, manuelle Profile, QXF-Roundtrips, Patch-Adressen, Kanäle, Modi, Heads, Aliase und den grafischen DMX-Wertebereichseditor.
---

# Fixture-Daten bis zur Konsole verfolgen

- Prüfe den Entwurf in `main/schoolprofile.cpp`, die Zuordnung in `main/schooldesk.cpp` und die betroffenen Klassen in `fixtureeditor/`. Für Dateisemantik sind `engine/src/qlcfixturedef.cpp`, `qlcfixturemode.cpp`, `qlcchannel.cpp` und `qlccapability.cpp` maßgeblich.
- Reproduziere den betroffenen Fall mit einer Kopie in einem temporären Verzeichnis. Verwende für dauerhafte Tests ein kleines selbst erstelltes Profil. Vergleiche beim Export und erneuten Laden die Bedeutung der Felder einschließlich Reihenfolge im Modus, Grob-/Feinbyte, Standardwerten, Presets, Ressourcen, Heads, „Wirkt auf“, Aliasen und physischen Daten, soweit im Profil vorhanden.
- Prüfe die beiden Bestätigungsstufen getrennt. „Profil übernehmen“ ändert den Entwurf. Erst „Übernehmen“ im Inspektor speichert die Zuordnung. Abbrechen oder ein fehlgeschlagener Import muss das ursprüngliche Fixture bewahren. Prüfe bei Namenskonflikten den Erhalt der Bibliotheksdatei.
- Prüfe für Patch-Änderungen die Umrechnung von UI-Adressen ab 1 auf interne Indizes ab 0. Ein Modus mit 14 Kanälen passt ab Adresse 499 bis 512. Ab 500 oder bei einer Überschneidung muss die Zuordnung scheitern. Vergleiche nach dem Speichern und Wiederöffnen des QXW die Zuordnung mit verfügbarer QXF-Bibliothek.

## Grafische Grenzen

Prüfe `fixtureeditor/rangebar.cpp`, `editchannel.cpp` und `rangebar_test.cpp`. Beim Teilen von 0–255 bei 8 müssen 0–7 und 8–255 entstehen. Verschiebe die Grenze per Drag und Pfeiltaste, teste Esc beim Ziehen und beide Übernahmeoptionen beim Zusammenführen. Prüfe 0, 1, 254 und 255, einzelne Werte sowie vorhandene Lücken. Vergleiche Balken, Tabelle und Funktionsname am Fader.

Führe bei Grenzänderungen `bash main/test-schooldesk.sh "$BUILD_DIR" ranges` aus, bei Modelländerungen `bash main/test-schooldesk.sh "$BUILD_DIR" fixtures`. Die Qt-Tests decken den vollständigen interaktiven Import- und Speicherweg nur teilweise ab. Prüfe den betroffenen Ablauf zusätzlich in der App.
