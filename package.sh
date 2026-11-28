#!/usr/bin/env bash
# Yomi-Game Mod Launcher - packaging (owner: Claude): NSIS setup.exe, portable zips, MSIX staging.
# The .appxbundle itself is produced on Windows by appx/BUILD_APPXBUNDLE.bat (makeappx + signtool, Windows SDK).
set -euo pipefail
cd "$(dirname "$0")"
V=0.0.2
mkdir -p Output
# 1) NSIS installer (x86 + x64 + ARM64 in one setup)
(cd installer && makensis -V2 YomiGameModLauncher.nsi)
# 2) Portable zips
python3 - <<EOF
import zipfile, os
V="$V"
readme = """Yomi-Game Mod Launcher %s - Ban portable / Portable edition
- Giai nen ra mot thu muc bat ky roi chay YomiGameModLauncher.exe (khong can cai dat).
- Du lieu (mod, preset, nhat ky) luu trong thu muc Data ben canh file exe (vi co file portable.txt).
- Extract anywhere and run YomiGameModLauncher.exe. Data is stored next to the exe (portable.txt).
- Windows 7 SP1+ (x86/x64), Windows 10/11 ARM64. https://github.com/YomiHub-Project/Yomi-Game-Mode
""" % V
for arch in ("x86","x64","arm64"):
    name = "Output/YomiGameModLauncher-%s-Portable-%s.zip" % (V, arch)
    with zipfile.ZipFile(name, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        root = "YomiGameModLauncher-%s-%s/" % (V, arch)
        z.write("build/YomiGameModLauncher-%s.exe" % arch, root + "YomiGameModLauncher.exe")
        z.write("build/YomiLoader64.exe", root + "YomiLoader64.exe")
        z.write("LICENSE", root + "LICENSE")
        z.writestr(root + "portable.txt", "portable\r\n")
        z.writestr(root + "README_PORTABLE.txt", readme.replace("\n", "\r\n"))
    print(name, os.path.getsize(name))
EOF
# 3) MSIX staging: refresh binaries
for a in x86 x64 arm64; do
  cp build/YomiGameModLauncher-$a.exe appx/stage/$a/YomiGameModLauncher.exe
  cp build/YomiLoader64.exe appx/stage/$a/YomiLoader64.exe
done
ls -la Output
