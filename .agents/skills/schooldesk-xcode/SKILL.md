---
name: schooldesk-xcode
description: Unterstütze lokale School-Desk-Builds unter macOS auf Apple Silicon, Xcode-Start, Qt-Abhängigkeiten, Deployment Target, Ad-hoc-Signierung und die Diagnose von Buildfehlern.
---

# Lokale Entwicklung auf dem Mac

- Prüfe den konkreten Fehler und die aktuelle Plattform. Lies bei Bedarf `platforms/macos/SchoolDesk-Test.md`. Im Mac-Checkout auf `schooldesk/macos` zuerst lokale Änderungen prüfen, zum Aktualisieren `git pull --ff-only` verwenden. Bei abweichender Historie die Ursache klären und lokale Arbeit bewahren.
- Bei normaler C++-Änderung im vorhandenen Projekt das Schema **qlcplus**, Ziel **My Mac** und **⌘R** verwenden. Bei Ersteinrichtung oder geänderter Konfiguration Xcode schließen und im Projektstamm `bash platforms/macos/SchoolDesk-Xcode.command` ausführen. Das Skript kann Homebrew-Pakete installieren, Qt herunterladen und öffnet `build-school-mac/xcode/qlcplus.xcodeproj`.
- Prüfe bei Fehlern die erste ursächliche Meldung im Xcode-Buildbericht oder für die Konfiguration in `build-school-mac/test.log`. Ermittle bei Bedarf mit `uname -m`, `sw_vers -productVersion` und `xcodebuild -version` die lokale Umgebung. Bei fehlendem Qt prüfe `QTDIR`, den Qt6-CMake-Pfad und das Cocoa-Plugin.
- Wenn das Mindestziel neuer als der Mac ist, prüfe `CMAKE_OSX_DEPLOYMENT_TARGET` im CMake-Cache. `platforms/macos/school-test.command` verwendet die Hauptversion des Hosts mit Minorversion 0 für alle Targets. Korrigiere dauerhafte Einstellungen in den CMake-Quellen oder im Startskript und erzeuge das Projekt erneut.
- Prüfe für Bundle und Signatur `platforms/macos/SchoolDesk-Xcode.cmake`. Die lokale Ad-hoc-Signatur mit Identität `-` setzt keine Developer-ID voraus. Das Entwicklungsbundle nutzt lokale Bibliotheken. Für Verteilung und Notarisierung ist ein gesonderter Auftrag erforderlich.
- Auf Linux lassen sich Shellsyntax, Widgets und Qt-Tests prüfen. Weise die lokale Mac-Prüfung als offen aus. Das Testskript in `main/` benötigt einen separaten Single-Config-Build. GitHub Actions bleiben für den lokalen Ablauf aus.
