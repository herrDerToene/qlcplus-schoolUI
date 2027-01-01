#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Local Qt Widgets development build. No install step or changes to ~/QLC+.app.
set -euo pipefail
if [[ $(uname -s) != Darwin ]]; then
    echo "Dieses Skript läuft nur unter macOS." >&2
    exit 1
fi
cd "$(dirname "$0")/../.."
src=$PWD
build="$src/build-school-mac"
run="$build/run"
mkdir -p "$run/MacOS" "$run/PlugIns" "$run/Resources/Translations"
exec > >(tee "$build/test.log") 2>&1
trap 'echo "Abbruch in Zeile $LINENO. Protokoll unter $build/test.log"' ERR
if ! xcode-select -p >/dev/null 2>&1; then
    echo "Bitte zuerst xcode-select --install ausführen und die Installation abschließen."
    exit 1
fi
export PATH="$PATH:/opt/homebrew/bin:/usr/local/bin"
if ! command -v brew >/dev/null; then
    echo "Bitte Homebrew von https://brew.sh/de/ installieren und das Skript erneut starten."
    exit 1
fi
prefix=$(brew --prefix)
export PATH="$prefix/bin:$PATH"
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig:$prefix/share/pkgconfig:${PKG_CONFIG_PATH:-}"

# Install missing dependencies only. Use the same Qt release as the macOS CI job.
missing=()
for formula in cmake ninja pkgconf mad libsndfile libftdi libusb python@3.12; do
    if ! brew list --versions "$formula" >/dev/null 2>&1; then
        missing+=("$formula")
    fi
done
if (( ${#missing[@]} )); then
    echo "Homebrew installiert fehlende Pakete: ${missing[*]}"
    brew install "${missing[@]}"
fi
export QTDIR="${QTDIR:-$build/qt/6.10.2/macos}"
if [[ ! -f "$QTDIR/lib/cmake/Qt6/Qt6Config.cmake" ]]; then
    if [[ "$QTDIR" != "$build/qt/6.10.2/macos" ]]; then
        echo "QTDIR zeigt auf keine Qt-6-Installation. Bitte unset QTDIR ausführen."
        exit 1
    fi
    "$(brew --prefix python@3.12)/bin/python3.12" -m venv "$build/venv"
    "$build/venv/bin/python" -m pip install 'aqtinstall>=3.3,<4'
    "$build/venv/bin/aqt" install-qt mac desktop 6.10.2 clang_64 -O "$build/qt" \
        -m qtimageformats qtmultimedia qtserialport qtwebsockets
fi
export PATH="$QTDIR/bin:$PATH"
# The installed SDK can be newer than the macOS version running Xcode.
# Set the target for the entire build (including plugins), even with an existing cache.
host_version=$(sw_vers -productVersion)
deployment_target="${host_version%%.*}.0"
echo "Lokales macOS $host_version · Mindestversion $deployment_target"
if [[ "${1:-}" == --xcode ]]; then
    project="$build/xcode"
    cmake -S "$src" -B "$project" -G Xcode -Dqmlui=OFF -DSCHOOL_DESK_DEFAULT=ON \
        -DCMAKE_OSX_DEPLOYMENT_TARGET="$deployment_target" -DQT_DIR="$QTDIR/lib/cmake/Qt6" -DCMAKE_PREFIX_PATH="$QTDIR;$prefix" \
        -DSCHOOL_DESK_QT="$QTDIR" -DCMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY=-
    echo "In Xcode das Schema qlcplus und My Mac wählen, dann ⌘R drücken."
    open "$project/qlcplus.xcodeproj"
    exit 0
fi
cmake -S "$src" -B "$build" -G Ninja -Dqmlui=OFF -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$deployment_target" -DQT_DIR="$QTDIR/lib/cmake/Qt6" -DCMAKE_PREFIX_PATH="$QTDIR;$prefix" \
    -DCMAKE_RUNTIME_OUTPUT_DIRECTORY="$run/MacOS"
cmake --build "$build" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}" \
    --target qlcplus artnet e131 loopback dmxusb midiplugin

# Keep build-tree rpaths. Mirror QLC+'s relative paths without installing a bundle.
for folder in Fixtures InputProfiles MidiTemplates ModifiersTemplates RGBScripts Gobos; do
    lower=$(printf '%s' "$folder" | tr '[:upper:]' '[:lower:]')
    ln -sfn "$src/resources/$lower" "$run/Resources/$folder"
done
for folder in platforms iconengines imageformats styles multimedia; do
    if [[ -d "$QTDIR/plugins/$folder" ]]; then
        ln -sfn "$QTDIR/plugins/$folder" "$run/PlugIns/$folder"
    fi
done
if [[ ! -d "$run/plugins" ]]; then
    ln -s PlugIns "$run/plugins"
fi
for plugin in artnet/src/libartnet E1.31/libe131 loopback/src/libloopback \
              dmxusb/src/libdmxusb midi/src/macx/libmidiplugin; do
    file="$build/plugins/$plugin.dylib"
    test -f "$file"
    ln -sfn "$file" "$run/PlugIns/${file##*/}"
done
find "$build/ui/src" "$build/plugins" -name '*_de_DE.qm' -exec cp {} "$run/Resources/Translations/" \;
if [[ -f "$QTDIR/translations/qtbase_de.qm" ]]; then
    cp "$QTDIR/translations/qtbase_de.qm" "$run/Resources/Translations/qtbase_de_DE.qm"
fi
test -r "$run/Resources/Fixtures/FixturesMap.xml"
echo "Starte QLC+ School Desk …"
"$run/MacOS/qlcplus" --school --locale de_DE "$@"
