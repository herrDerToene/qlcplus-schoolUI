# School Desk unter macOS

- Stelle Quellcodeänderungen wie bisher auf dem Branch `schooldesk/macos` bereit. Der lokale Checkout wird mit `git pull --ff-only` aktualisiert.
- Kompiliere, signiere und teste die macOS-App lokal mit Xcode auf Apple Silicon. Bei Bedarf erzeugt `bash platforms/macos/SchoolDesk-Xcode.command` das Xcode-Projekt.
- Starte GitHub-Actions-Builds für School Desk nur auf ausdrücklichen Wunsch. Lass die automatischen Builds bei Pushes deaktiviert, bis der Nutzer ihre Reaktivierung verlangt.
