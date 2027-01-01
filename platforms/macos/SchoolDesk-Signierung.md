# School Desk auf deinem Mac signieren

GitHub Actions erstellt ein Testpaket ohne Developer-ID-Signatur. Die Signierung und das Anheften des Notarisierungstickets laufen auf deinem Mac. Zur Prüfung erhält Apple eine ZIP der signierten App. Der private Schlüssel bleibt im Schlüsselbund. Weder ein P12-Export noch Apple-Zugangsdaten bei GitHub sind nötig.

## Einmal vorbereiten

1. **Xcode** installieren, einmal öffnen und die angebotenen Komponenten installieren. Im Terminal mit `xcrun --find notarytool` prüfen, ob das Apple-Werkzeug verfügbar ist.
2. Unter **Xcode → Settings → Accounts** den Apple Account und das bezahlte Team auswählen. Unter **Manage Certificates…** nach **Developer ID Application** schauen. Falls noch kein solches Zertifikat vorhanden ist, über **+** eines erstellen. Bei Organisationskonten kann dafür der Account Holder erforderlich sein. Wenn ein Zertifikat bereits auf einem anderen Mac existiert, dort signieren oder vorher mit dem Team abstimmen.
3. Im Terminal zeigt `security find-identity -v -p codesigning` die verfügbaren Identitäten. Für diese App muss **Developer ID Application** mit privatem Schlüssel vorhanden sein.
4. Unter [account.apple.com](https://account.apple.com/) bei „Anmeldung und Sicherheit“ ein **anwendungsspezifisches Passwort** für die Notarisierung erzeugen. Das Skript fragt beim ersten Lauf nach der E-Mail-Adresse. Das Passwort ausschließlich in der Eingabeaufforderung von Apples `notarytool` eingeben. Es wird im lokalen Schlüsselbund unter `SchoolDesk-TEAMID` hinterlegt. Kein normales Apple-Passwort, keine Datei und kein Passwort an GitHub oder in einen Chat senden.

## Erster Download für Apple Silicon

[Original-ZIP des Builds 145750bbd](https://github.com/herrDerToene/qlcplus-schoolUI/actions/runs/53151563285/artifacts/18406988588) nach Anmeldung bei GitHub herunterladen und **nicht entpacken**. Das Skript kennt die GitHub-Prüfsumme dieser Datei. Für diesen Download kannst du direkt bei Schritt 3 weitermachen. Falls der Browser automatisch entpackt, die innere ZIP wählen und die Prüfsumme aus der [Zusammenfassung](https://github.com/herrDerToene/qlcplus-schoolUI/actions/runs/53151563285) verwenden.

## Eine Version signieren

1. Den gewünschten [GitHub-Actions-Lauf](https://github.com/herrDerToene/qlcplus-schoolUI/actions/workflows/schooldesk-macos.yml) auf dem Branch `schooldesk/macos` öffnen. Den Commit und die Architektur prüfen. Nur Code signieren, dem du vertraust. Eine passende Prüfsumme bestätigt die Übereinstimmung mit dem Build, nicht die Vertrauenswürdigkeit des Codes.
2. Unter **Artifacts** die ZIP mit dem Zusatz `unsigned` laden. Die äußere ZIP oder die darin enthaltene `SchoolDesk-Build.zip` aufbewahren. Nicht die enthaltene App starten. Die 64 Zeichen der SHA-256-Prüfsumme für die innere ZIP aus der **Zusammenfassung** des Laufs kopieren. Die separate Prüfsumme des äußeren GitHub-Artefakts ist dafür ungeeignet.
3. Das separate Signierpaket einmal entpacken und alle vier Dateien zusammenlassen. Das Skript und seinen Helfer vor der ersten Verwendung prüfen und diese lokale Kopie für weitere Builds behalten. **SchoolDesk-Signieren.command** doppelklicken. Falls macOS das heruntergeladene Skript beim ersten Mal blockiert, im Terminal `bash ` mit Leerzeichen eingeben, die geprüfte `.command`-Datei ins Fenster ziehen und Return drücken.
4. Im Dateidialog die Build-ZIP auswählen, bei Aufforderung die Prüfsumme im Terminal einsetzen und Return drücken. Bei mehreren Identitäten die gewünschte Nummer wählen. Nach Kontrolle des Zertifikatnamens mit **j** bestätigen. Die Schlüsselbundabfrage für `codesign` nur während dieses Vorgangs erlauben.
5. Das Terminal offen lassen. Erst nach Apples Annahme und erfolgreicher Kontrolle mit `codesign`, `stapler` und `spctl` zeigt der Finder die fertige **School Desk.app** in einem neuen Ordner unter **Downloads**. Dort liegt auch die notarisiert verpackte **SchoolDesk.zip**. Die App nach „Programme“ ziehen. Eine normale Rückfrage beim ersten Öffnen oder zu Netzwerk- und Mikrofonzugriffen ist weiterhin möglich.

Falls Apple die App ablehnt, zeigt das Skript den Befehl für den Prüfbericht. Bei Netzwerkproblemen erneut versuchen. Bei abgelaufenem Passwort im Schlüsselbundprofil die Zugangsdaten über `xcrun notarytool store-credentials` aktualisieren.
