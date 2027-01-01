#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Keep the private key in the local keychain. Never run code from the downloaded app.
set -euo pipefail
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
umask 077
fail() { printf '\n%s\n' "$*" >&2; exit 1; }
[[ $(uname -s) == Darwin ]] || fail "Bitte auf deinem Mac starten."
here=$(cd "$(dirname "$0")" && pwd)
xcrun --find notarytool >/dev/null && xcrun --find stapler >/dev/null ||
    fail "Bitte Xcode installieren und einmal öffnen."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/schooldesk.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
trap 'echo "Abbruch in Zeile $LINENO. Die ursprüngliche ZIP bleibt erhalten." >&2' ERR

archive=${1:-}
if [[ -z "$archive" ]]; then
    archive=$(osascript -e 'POSIX path of (choose file with prompt "School Desk – Build-ZIP aus GitHub Actions wählen" of type {"public.zip-archive"})')
fi
[[ -f "$archive" ]] || fail "ZIP nicht gefunden."
# Pin the first ARM64 artifact (#18406988588, commit 145750bbd). Later builds
# publish a separate digest of the inner ZIP in their GitHub job summary.
echo "Nur Builds aus einem geprüften Commit von herrDerToene/qlcplus-schoolUI signieren."
cp "$archive" "$tmp/input.zip"
outer=$(shasum -a 256 "$tmp/input.zip" | cut -d ' ' -f 1)
if unzip -Z1 "$tmp/input.zip" 'SchoolDesk-Build.zip' >/dev/null 2>&1; then
    unzip -p "$tmp/input.zip" 'SchoolDesk-Build.zip' > "$tmp/build.zip"
else
    mv "$tmp/input.zip" "$tmp/build.zip"
fi
if [[ "$outer" == 761f2807bb22b19e83b4658c56773d53d0411ab6504574198ad1cfe7368f8f1e ]]; then
    echo "GitHub-Build 145750bbd · Apple Silicon · SHA-256 bestätigt."
else
    read -r -p "SHA-256 aus der Zusammenfassung des GitHub-Laufs einfügen: " expected
    actual=$(shasum -a 256 "$tmp/build.zip" | cut -d ' ' -f 1)
    [[ "$expected" == "$actual" ]] || fail "Prüfsumme stimmt nicht überein. Keine Signierung."
fi
ditto -x -k "$tmp/build.zip" "$tmp/unpacked"
app="$tmp/unpacked/School Desk.app"
plist="$app/Contents/Info.plist"
[[ -d "$app" && ! -L "$app" && -f "$plist" ]] || fail "School Desk.app fehlt."
[[ $(plutil -extract CFBundleIdentifier raw "$plist") == com.github.herrdertoene.schooldesk &&
   $(plutil -extract CFBundleExecutable raw "$plist") == qlcplus ]] || fail "Unerwartetes App-Bundle."
app_root=$(realpath "$app")
while IFS= read -r -d '' link; do
    target=$(realpath "$link") || fail "Ungültiger Link im App-Bundle."
    [[ "$target" == "$app_root/"* ]] || fail "Link außerhalb des App-Bundles."
done < <(find "$app" -type l -print0)

identities=()
count=0
while IFS= read -r line; do
    identities[count]="$line"
    count=$((count + 1))
done < <(security find-identity -v -p codesigning | sed -n 's/.*"\(Developer ID Application: .* ([A-Z0-9]*)\)"$/\1/p')
case $count in
    0) fail "Kein gültiges Zertifikat »Developer ID Application« mit privatem Schlüssel im Schlüsselbund gefunden." ;;
    1) identity=${identities[0]} ;;
    *) PS3="Nummer des Zertifikats: "
       select identity in "${identities[@]}"; do [[ -n "$identity" ]] && break; done ;;
esac
team=${identity##*(}
team=${team%)}
profile="SchoolDesk-$team"
echo "Signatur mit $identity"
read -r -p "Diese App signieren und zur Notarisierung an Apple senden? [j/N] " answer
[[ "$answer" == j || "$answer" == J ]] || exit 0
if ! xcrun notarytool history --keychain-profile "$profile" >/dev/null 2>&1; then
    echo "Apple-Zugang einrichten. Das anwendungsspezifische Passwort direkt bei notarytool eingeben."
    echo "Bei Netzwerkproblemen mit Ctrl-C abbrechen und später erneut versuchen."
    read -r -p "E-Mail-Adresse deines Apple Accounts: " apple_id
    [[ -n "$apple_id" ]] || fail "E-Mail-Adresse fehlt."
    xcrun notarytool store-credentials "$profile" --apple-id "$apple_id" --team-id "$team"
fi

bash "$here/sign_app.sh" "$app" "$identity" "$here/qlcplus.entitlements"
codesign -dv --verbose=4 "$app" 2>&1 | grep '^Authority=Developer ID Application:'
ditto -c -k --keepParent "$app" "$tmp/submit.zip"
echo "Apple prüft die App. Das kann einige Minuten dauern."
xcrun notarytool submit "$tmp/submit.zip" --keychain-profile "$profile" \
    --wait --output-format json > "$tmp/result.json"
status=$(plutil -extract status raw "$tmp/result.json")
if [[ "$status" != Accepted ]]; then
    id=$(plutil -extract id raw "$tmp/result.json")
    fail "Apple-Status $status. Details mit xcrun notarytool log $id --keychain-profile $profile"
fi
xcrun stapler staple "$app"
ditto -c -k --keepParent "$app" "$tmp/SchoolDesk.zip"
ditto -x -k "$tmp/SchoolDesk.zip" "$tmp/check"
verified="$tmp/check/School Desk.app"
codesign --verify --deep --strict --verbose=2 "$verified"
xcrun stapler validate "$verified"
spctl --assess --type execute --verbose=4 "$verified"
out=$(mktemp -d "$HOME/Downloads/SchoolDesk-Notarisiert.XXXXXXXX")
mv "$tmp/SchoolDesk.zip" "$out/"
mv "$verified" "$out/"
echo "Signatur und Apple-Ticket geprüft. Fertig in $out"
open -R "$out/School Desk.app"
