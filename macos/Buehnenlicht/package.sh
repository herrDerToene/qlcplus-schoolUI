#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
app="$work/Bühnenlicht.app"
bin="$app/Contents/MacOS/Buehnenlicht"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources" dist
for arch in arm64 x86_64; do
  swift build -c release --arch "$arch"
  cp "$(swift build -c release --arch "$arch" --show-bin-path)/Buehnenlicht" "$work/$arch"
done
lipo -create "$work/arm64" "$work/x86_64" -output "$bin"
chmod 755 "$bin"
lipo "$bin" -verify_arch arm64 x86_64
mkdir -p "$app/Contents/Helpers"
ditto Runtime/SchoolEngine.app "$app/Contents/Helpers/SchoolEngine.app"
cp Runtime/modes.json "$app/Contents/Resources/"
cp ../../COPYING "$app/Contents/Resources/"
cat > "$app/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
  <key>CFBundleExecutable</key><string>Buehnenlicht</string>
  <key>CFBundleIdentifier</key><string>de.herrdertoene.buehnenlicht</string>
  <key>CFBundleName</key><string>Bühnenlicht</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>0.1.0</string>
  <key>CFBundleVersion</key><string>${GITHUB_RUN_NUMBER:-1}</string>
  <key>LSMinimumSystemVersion</key><string>13.0</string>
  <key>NSHighResolutionCapable</key><true/>
  <key>NSLocalNetworkUsageDescription</key><string>Art-Net sendet Lichtwerte an den gewählten DMX-Empfänger.</string>
  <key>NSPrincipalClass</key><string>NSApplication</string>
</dict></plist>
PLIST
plutil -lint "$app/Contents/Info.plist"
codesign --force --sign - --timestamp=none "$app"
zipfile="dist/Buehnenlicht-macOS.zip"
ditto -c -k --keepParent "$app" "$zipfile"
ditto -x -k "$zipfile" "$work/test"
copy="$work/test/Bühnenlicht.app"
codesign --verify --strict --verbose "$copy"
test -x "$copy/Contents/MacOS/Buehnenlicht"
python3 - "$copy/Contents/MacOS/Buehnenlicht" <<'PY'
import socket, subprocess, sys
with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as receiver:
    receiver.bind(('127.0.0.1',6454))
    receiver.settimeout(3)
    subprocess.run([sys.argv[1], '--check-engine'],check=True,timeout=25)
    for _ in range(50):
        packet = receiver.recv(600)
        assert len(packet)==530 and packet[:12]==b'Art-Net\0\x00\x50\x00\x0e'
        if packet[527]==128:
            print("Loopback Art-Net received at DMX address 510")
            break
    else:
        raise RuntimeError("Missing channel value")
PY
"$copy/Contents/MacOS/Buehnenlicht" &
pid=$!
sleep 4
kill -0 "$pid"
kill "$pid"
wait "$pid" || true
shasum -a 256 "$zipfile"
