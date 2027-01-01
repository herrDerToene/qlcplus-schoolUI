# Bühnenlicht • AppKit und QLC+

## Erste Einrichtung
1. Die ZIP aus dem Workflow „AppKit macOS“ entpacken und Bühnenlicht.app öffnen. Ohne Freigabe gibt es keine Netzwerkausgabe.
2. Entsperren, gegebenenfalls „Licht aus“ wählen und „Scheinwerfer“ öffnen. Die Geräteliste gilt für alle Produktionen dieses Mac-Benutzers.
3. „+ Scheinwerfer“ wählen. Modell suchen und den am Gerät gewählten Kanalmodus abgleichen. Für einen reinen Dimmer, RGB, RGBW oder Dimmer + RGB gibt es Standardprofile. Nur bei exakt passender Reihenfolge verwenden.
4. DMX-Startadresse (1–512), Name und Bereich eintragen. Im letzten Schritt jeden Kanal anhand des Handbuchs prüfen. Bei Abweichungen abbrechen. Die Adresse am Gerät muss manuell eingestellt sein.
5. „Simulieren“ zeigt die berechneten Kanalwerte für drei Sekunden. Erst auf einem eigenen Lichtuniversum mit überprüfter Belegung „Art-Net verbinden“ wählen. IPv4 des Nodes und dessen nullbasierte Port-Adresse eintragen. 127.0.0.1 bleibt auf dem Mac.
6. „Live testen“ fordert drei Sekunden lang 20 % an. Bei separatem Master werden die Farbkanäle voll gesetzt. Die reale Helligkeit hängt vom Gerät ab. Mit „Test stoppen“ wird ein Nullbild gesendet.
7. „Fertig“ und „Sperren“ wählen. Die Lehrkraft kann die Szenen starten und dimmen. „Ganze Bühne“ umfasst alle Geräte, ein Einzelbereich nur seine zugeordneten Geräte. Die Netzwerkausgabe muss nach jedem Neustart erneut freigegeben werden.
8. Vor Umbauten „Licht aus“ und unter „Scheinwerfer“ die Ausgabe ausschalten. Sperren verhindert Änderungen und beendet keine laufende Ausgabe.

## Grenzen dieser Testversion
Eine eigene Art-Net-Unicast-Ausgabe sendet ein vollständiges Universum mit 512 Werten über UDP 6454. Das Ergebnis kommt aus QLC+ Universe und GrandMaster. Eine erfolgreiche Sendung bestätigt keinen Hardwareempfang. Keine automatische Geräteerkennung, USB-Plugins oder Rückmeldung. Nur Lichtgeräte auf einem separaten Universum verwenden. Auch der Wert 0 kann bei Sonderfunktionen Aktionen auslösen. Kein Einsatz für sicherheitsrelevante Geräte oder unbeaufsichtigten Veranstaltungsbetrieb.

Die QXF-Dateien des Forks werden beim Build mit QLCFixtureDef eingelesen. Die automatische Zuordnung beschränkt sich auf einfache 8-Bit-Intensitäts- und RGBWA-Kanäle. Mehrbereichskanäle, Shutter, Strobe, Bewegungen und weitere Sonderfunktionen bleiben auf 0. Die schematische Schwenkvorschau bewegt keine Hardware. Ohne geöffneten Shutter kann ein Gerät dunkel bleiben. Der Gerätemodus allein garantiert keine passende Belegung. Gespeicherte Profile behalten ihre Kanalzuordnung bis zur Bearbeitung.

## Entwicklung
macOS 13+, Xcode, CMake, pkg-config und universelles Qt 6.8.3 mit Multimedia. QT_ROOT_DIR auf das macos-Verzeichnis der Qt-Installation setzen. Im Paketordner zuerst bash engine.sh und danach bash package.sh ausführen. SwiftPM allein startet nur die Oberfläche. Der Pakettest startet das entpackte Programm mit --check-engine und prüft Art-Net über Loopback. Der C++-Prozess verarbeitet pro Anfrage ein Masterbyte und 512 Kanalwerte und liefert 512 Werte zurück. GUI und Audio laufen weiterhin in AppKit und AVFoundation.

QLC+ und seine Gerätebibliothek stammen aus diesem Fork, siehe COPYING im Repository. Qt wird dynamisch eingebunden.
