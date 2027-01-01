#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Package a local-test build for Apple Silicon. No Apple account or signing key.
set -euo pipefail
app="$RUNNER_TEMP/School Desk.app"
contents="$app/Contents"
archive="$RUNNER_TEMP/SchoolDesk-Build.zip"
test -f "$contents/Resources/Fixtures/FixturesMap.xml"
test -f "$contents/PlugIns/libartnet.dylib"
test -f "$contents/PlugIns/libdmxusb.dylib"
lipo "$contents/MacOS/qlcplus" -verify_arch arm64

# Sign nested code first, then seal the bundle. This is an ad hoc signature.
find "$contents" -type f -name '*.dylib' -exec codesign --force --sign - {} +
find "$contents/Frameworks" -maxdepth 1 -name '*.framework' -exec codesign --force --sign - {} +
find "$contents/MacOS" -type f ! -name qlcplus -exec codesign --force --sign - {} +
codesign --force --sign - "$app"
ditto -c -k --keepParent "$app" "$archive"

# Test what the user will actually extract, without the build's Qt environment.
ditto -x -k "$archive" "$RUNNER_TEMP/unpacked"
copy="$RUNNER_TEMP/unpacked/School Desk.app"
codesign --verify --deep --strict --verbose=2 "$copy"
if [[ $(uname -m) != arm64 ]]; then
    echo "ARM64 signature verified. Skipping native launch on Intel."
    exit 0
fi
unset QT_PLUGIN_PATH QML2_IMPORT_PATH DYLD_LIBRARY_PATH DYLD_FRAMEWORK_PATH
"$copy/Contents/MacOS/qlcplus" --version
log="$RUNNER_TEMP/schooldesk-start.log"
DYLD_PRINT_LIBRARIES=1 "$copy/Contents/MacOS/qlcplus" >"$log" 2>&1 &
pid=$!
sleep 8
if ! kill -0 "$pid" 2>/dev/null; then
    tail -100 "$log"
    exit 1
fi
kill "$pid"
wait "$pid" || true
if grep -E '^dyld.*(/opt/homebrew/|/Users/runner/work/)' "$log"; then
    echo "Found a runtime dependency outside the app"
    exit 1
fi
echo "Extracted ARM64 app passed signature and startup checks"
