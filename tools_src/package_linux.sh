#!/usr/bin/env bash
# Builds the Linux packages of Yomi-Game Mod Launcher from the Windows x64 portable zip (run from repo root):
#   Output/YomiGameModLauncher-<ver>-Linux-x86_64.tar.gz   (install.sh + launcher script + app)
#   Output/YomiGameModLauncher-<ver>-x86_64.AppImage        (when appimagetool is available: APPIMAGETOOL=/path)
# The app itself is the signed Windows x64 build; on Linux it runs through Wine/Proton (see docs/LINUX.md).
set -euo pipefail
VER="${1:-0.1.1}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ZIP="$ROOT/Output/YomiGameModLauncher-$VER-Portable-x64.zip"
WORK="$ROOT/build/linux"
NAME="YomiGameModLauncher-$VER-Linux-x86_64"
[ -f "$ZIP" ] || { echo "missing $ZIP (build the Windows portable first)" >&2; exit 1; }
rm -rf "$WORK"; mkdir -p "$WORK/$NAME/app"

# ---- tar.gz
unzip -q "$ZIP" -d "$WORK/unz"
SRC="$(dirname "$(find "$WORK/unz" -name YomiGameModLauncher.exe | head -1)")"
cp -rf "$SRC"/* "$WORK/$NAME/app/"   # 0.0.5: + 7z/ (7zz.exe) and docs/ subfolders
[ -f "$WORK/$NAME/app/portable.txt" ] || echo "portable" > "$WORK/$NAME/app/portable.txt"
for f in yomi-game-mod-launcher.sh install.sh yomi-game-mod-launcher.desktop yomi-game-mod-launcher.png; do
    cp -f "$ROOT/linux/$f" "$WORK/$NAME/"
done
mkdir -p "$WORK/$NAME/icons" && cp -f "$ROOT/linux/icons/"*.png "$WORK/$NAME/icons/"   # 0.1.1 logo sizes
cp -f "$ROOT/docs/LINUX.md" "$WORK/$NAME/README-LINUX.md"
cp -f "$ROOT/LICENSE" "$WORK/$NAME/"
chmod -R u=rwX,go=rX "$WORK/$NAME"                     # files copied from Windows/NTFS can be 0700
chmod 0755 "$WORK/$NAME/"*.sh
(cd "$WORK" && tar --owner=0 --group=0 -czf "$ROOT/Output/$NAME.tar.gz" "$NAME")
echo "built Output/$NAME.tar.gz ($(stat -c %s "$ROOT/Output/$NAME.tar.gz") bytes)"

# ---- AppImage
AD="$WORK/AppDir"
mkdir -p "$AD/usr/bin" "$AD/usr/share/yomi-game-mod-launcher/app"
cp -rf "$WORK/$NAME/app/"* "$AD/usr/share/yomi-game-mod-launcher/app/"
cp -f "$ROOT/linux/yomi-game-mod-launcher.sh" "$AD/usr/bin/"
cp -f "$ROOT/linux/AppRun" "$AD/AppRun"
cp -f "$ROOT/linux/yomi-game-mod-launcher.png" "$AD/yomi-game-mod-launcher.png"
sed 's|@EXEC@|yomi-game-mod-launcher.sh|' "$ROOT/linux/yomi-game-mod-launcher.desktop" > "$AD/yomi-game-mod-launcher.desktop"
chmod -R u=rwX,go=rX "$AD"
chmod 0755 "$AD/AppRun" "$AD/usr/bin/yomi-game-mod-launcher.sh"
if [ -n "${APPIMAGETOOL:-}" ] && [ -x "$APPIMAGETOOL" ]; then
    ARCH=x86_64 "$APPIMAGETOOL" --no-appstream "$AD" "$ROOT/Output/YomiGameModLauncher-$VER-x86_64.AppImage"
    echo "built Output/YomiGameModLauncher-$VER-x86_64.AppImage"
else
    echo "APPIMAGETOOL not set: AppDir ready at $AD (run: ARCH=x86_64 appimagetool $AD)"
fi
