# SPDX-License-Identifier: Apache-2.0
"""Resolve Homebrew dependencies of the macOS test build, including USB plugins."""
from pathlib import Path
import shutil
import subprocess
import sys

contents = Path(sys.argv[1]) / "Contents"
frameworks = contents / "Frameworks"
prefix = subprocess.check_output(["brew", "--prefix"], text=True).strip() + "/"
pending = list(contents.rglob("*.dylib")) + list((contents / "MacOS").iterdir())
seen = set()
while pending:
    binary = pending.pop().resolve()
    if binary in seen or not binary.is_file():
        continue
    seen.add(binary)
    lines = subprocess.check_output(["otool", "-L", str(binary)], text=True).splitlines()
    for line in lines[1:]:
        dep = line.strip().split(" (compatibility version")[0]
        if not dep.startswith(prefix):
            continue
        target = frameworks / Path(dep).name
        if not target.exists():
            shutil.copyfile(dep, target)
            pending.append(target)
        if target.resolve() == binary:
            continue  # LC_ID_DYLIB of the library itself
        binary.chmod(binary.stat().st_mode | 0o200)
        subprocess.run(["install_name_tool", "-change", dep,
                        "@executable_path/../Frameworks/" + target.name, str(binary)], check=True)
