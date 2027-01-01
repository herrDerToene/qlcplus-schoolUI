# School Desk auf dem Mac testen

Dieses Paket enthält den Quellstand der neuen Qt-Widgets-Oberfläche. Der erste Start benötigt Internet, mehrere GB freien Speicher, die Apple-Entwicklerwerkzeuge und [Homebrew](https://brew.sh/de/). Für die Qt-Version orientiert sich der Build am macOS-15-Job des Projekts. Der Xcode-Einstieg ist für lokale Entwicklung auf einem Apple-Silicon-Mac gedacht.

## Lokal mit Xcode starten und signieren

1. Installiere die vollständige Xcode-App, öffne sie einmal und installiere die angebotenen Komponenten. Installiere [Homebrew](https://brew.sh/de/), falls es fehlt.
2. Entpacke die Quellen an einem festen Ort, zum Beispiel unter `~/Developer`. Starte im entpackten Ordner `platforms/macos/SchoolDesk-Xcode.command`. Alternativ im Terminal im Quellordner `bash platforms/macos/SchoolDesk-Xcode.command` ausführen.
3. Das Skript installiert fehlende Homebrew-Pakete, lädt Qt 6.10.2 lokal und erzeugt mit CMake das Projekt `build-school-mac/xcode/qlcplus.xcodeproj`. In Xcode das Schema **qlcplus** und das Ziel **My Mac** wählen. Mit **⌘R** bauen und starten.
4. Die lokale Ad-hoc-Signatur (Sign to Run Locally) ist voreingestellt. Dafür ist kein Apple-Entwicklerteam erforderlich. Die App startet direkt in School Desk. Unter Products → qlcplus.app → Show in Finder findest du das lokale Produkt.

Das Skript setzt die Mindestversion aller Targets auf die Hauptversion des installierten macOS. Beispielsweise wird für macOS 27.2.1 das Deployment Target 27.0 verwendet, unabhängig von der SDK-Version. Bei einer falschen Mindestversion das Projekt schließen, im geklonten Ordner `git pull --ff-only` und anschließend `bash platforms/macos/SchoolDesk-Xcode.command` ausführen. Die erneute Konfiguration verwendet den bisherigen Build-Ordner.

Bei weiteren Änderungen genügt ⌘R. Die App greift auf Bibliotheken im Build-Ordner und auf die lokal installierten Abhängigkeiten zu. Für die Weitergabe das vollständige App-Paket aus GitHub Actions verwenden. Xcode-Projektdateien erzeugt CMake bei Bedarf neu. Dauerhafte Einstellungen in den CMake-Dateien ändern.

## Alternativ im Terminal mit Ninja starten

1. ZIP entpacken und im Terminal in den entpackten Ordner wechseln. Dazu `cd ` mit Leerzeichen eingeben, den Ordner aus dem Finder ins Terminal ziehen und Return drücken.
2. Falls die Apple-Werkzeuge fehlen, `xcode-select --install` ausführen und die Installation abwarten. Falls Homebrew fehlt, der Anleitung auf brew.sh folgen.
3. `bash platforms/macos/school-test.command` ausführen und das Terminal geöffnet lassen. Das Skript installiert fehlende Homebrew-Pakete und lädt Qt 6.10.2 über aqtinstall in den lokalen Build-Ordner. Es baut QLC+ mit Art-Net, E1.31, Loopback, DMX USB und MIDI und startet School Desk direkt. Weitere Starts verwenden denselben Befehl und die vorhandenen Build-Dateien.

Die installierte QLC+-App bleibt erhalten. Der Test verwendet dieselben lokalen QLC+-Einstellungen und Benutzerprofile. Vor dem Test die andere QLC+-Instanz beenden und die bisherigen Ein- und Ausgänge notieren. Änderungen der Zuordnungen gelten sofort. Für bestehende Shows mit einer Kopie der QXW-Datei arbeiten.

## Erster Test ohne Hardware

Unter **Einstellungen → Ein- und Ausgänge** die Belegung kontrollieren. Für den ersten Test ohne Geräte einen freien Ausgang oder Loopback verwenden. Unter **Fixtures** ein manuelles Fixture mit drei Kanälen an Adresse 1 anlegen. Unter **Konsole** im selben Universum die ersten drei Fader bewegen. Das Projekt unter neuem Namen speichern, erneut öffnen und die Kanalnamen kontrollieren.

Falls der Start scheitert, stehen die Meldungen in `build-school-mac/test.log`. Bei einem verschobenen Quellordner das ZIP neu entpacken und aus dem frischen Ordner starten.
