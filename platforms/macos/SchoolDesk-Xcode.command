#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
set -eu
cd "$(dirname "$0")"
if ! xcodebuild -version >/dev/null 2>&1 && [[ -d /Applications/Xcode.app ]]; then
    export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
fi
if ! xcodebuild -version; then
    echo "Bitte die vollständige Xcode-App installieren und einmal öffnen."
    exit 1
fi
exec /bin/bash ./school-test.command --xcode
