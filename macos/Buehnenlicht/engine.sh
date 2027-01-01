#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
root="$(cd ../.. && pwd)"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# Isolated CMake source tree leaves upstream's desktop build unchanged.
cp -R "$root"/{engine,plugins,hotplugmonitor,variables.cmake,coverage.cmake} "$tmp/"
cp Engine/main.cpp "$tmp/bridge.cpp"
sed '/^add_subdirectory(hotplugmonitor)/,$d' "$root/CMakeLists.txt" > "$tmp/CMakeLists.txt"
sed -i '' 's/set(QLC_LIB_TYPE SHARED)/set(QLC_LIB_TYPE STATIC)/' "$tmp/variables.cmake"
cat >> "$tmp/CMakeLists.txt" <<'CMAKE'
add_subdirectory(hotplugmonitor/src)
add_subdirectory(engine/audio/src)
add_subdirectory(engine/src)
add_executable(SchoolEngine MACOSX_BUNDLE bridge.cpp)
target_include_directories(SchoolEngine PRIVATE engine/src)
target_link_libraries(SchoolEngine PRIVATE qlcplusengine Qt6::Qml Qt6::Network Qt6::Widgets)
set_target_properties(SchoolEngine PROPERTIES BUILD_WITH_INSTALL_RPATH TRUE INSTALL_RPATH "@executable_path/../Frameworks")
CMAKE
cmake -S "$tmp" -B "$tmp/build" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_CXX_STANDARD=17 -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" \
  -DCMAKE_PREFIX_PATH="$QT_ROOT_DIR" -DCMAKE_UNITY_BUILD=OFF
cmake --build "$tmp/build" --target SchoolEngine --parallel 4
mkdir -p Runtime
cp -R "$tmp/build/SchoolEngine.app" Runtime/
app=Runtime/SchoolEngine.app
# This QCoreApplication needs frameworks only, no Qt GUI or device plugins.
python3 - "$app" "$QT_ROOT_DIR/lib" <<'PY'
import pathlib, subprocess, sys, re, shutil
app, qt = map(pathlib.Path, sys.argv[1:])
dest = app/'Contents/Frameworks'
dest.mkdir(exist_ok=True)
queue = [app/'Contents/MacOS/SchoolEngine']
while queue:
    binary = queue.pop()
    links = subprocess.check_output(['otool','-L',str(binary)],text=True)
    for name in set(re.findall(r'@rpath/(Qt\w+)\.framework/',links)):
        target = dest/(name+'.framework')
        if target.exists(): continue
        shutil.copytree(qt/target.name,target,symlinks=True,ignore=shutil.ignore_patterns('Headers','Modules','*.prl','*.dSYM'))
        queue.append(target/'Versions/A'/name)
PY
codesign --force --deep --sign - --timestamp=none "$app"
bin="$app/Contents/MacOS/SchoolEngine"
lipo "$bin" -verify_arch arm64 x86_64
"$bin" "$root/resources/fixtures" Runtime/modes.json 2>"$tmp/catalog.log" || { tail "$tmp/catalog.log"; exit 1; }
tail -1 "$tmp/catalog.log"
