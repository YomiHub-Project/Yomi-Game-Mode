#!/usr/bin/env bash
# Yomi-Game Mod Launcher 0.1.1 — per-user install on Linux (no root needed).
#   ./install.sh            install into ~/.local/share/yomi-game-mod-launcher, add menu entry + ~/.local/bin command
#   ./install.sh --uninstall  remove program files and menu entry (keeps your mods/data in .../app/Data and the Wine prefix)
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DATA_HOME="${XDG_DATA_HOME:-$HOME/.local/share}"
DEST="$DATA_HOME/yomi-game-mod-launcher"
BIN="$HOME/.local/bin"
DESKTOP="$DATA_HOME/applications/yomi-game-mod-launcher.desktop"
ICON="$DATA_HOME/icons/hicolor/256x256/apps/yomi-game-mod-launcher.png"

if [ "${1:-}" = "--uninstall" ]; then
    rm -f "$BIN/yomi-game-mod-launcher" "$DESKTOP" "$ICON" "$DEST/yomi-game-mod-launcher.sh"
    for s in 48 64 128 512; do rm -f "$DATA_HOME/icons/hicolor/${s}x${s}/apps/yomi-game-mod-launcher.png"; done   # 0.1.1
    find "$DEST/app" -maxdepth 1 -type f \( -name '*.exe' -o -name '*.dll' -o -name 'VERSION' -o -name '*.txt' \) ! -name 'portable.txt' -delete 2>/dev/null || true
    echo "Removed. Your data is kept in $DEST/app/Data and $DEST/prefix (delete them manually if you want)."
    exit 0
fi

[ -f "$HERE/app/YomiGameModLauncher.exe" ] || { echo "app/YomiGameModLauncher.exe missing next to install.sh" >&2; exit 1; }
mkdir -p "$DEST/app" "$BIN" "$(dirname "$DESKTOP")" "$(dirname "$ICON")"
find "$HERE/app" -maxdepth 1 -type f -exec cp -f {} "$DEST/app/" \;
cp -f "$HERE/yomi-game-mod-launcher.sh" "$DEST/yomi-game-mod-launcher.sh"
chmod +x "$DEST/yomi-game-mod-launcher.sh"
ln -sf "$DEST/yomi-game-mod-launcher.sh" "$BIN/yomi-game-mod-launcher"
cp -f "$HERE/yomi-game-mod-launcher.png" "$ICON"
for s in 48 64 128 512; do   # 0.1.1: hicolor sizes from the logo sheet (crisp menu/taskbar icons)
    [ -f "$HERE/icons/${s}x${s}.png" ] || continue
    mkdir -p "$DATA_HOME/icons/hicolor/${s}x${s}/apps"; cp -f "$HERE/icons/${s}x${s}.png" "$DATA_HOME/icons/hicolor/${s}x${s}/apps/yomi-game-mod-launcher.png"
done
sed "s|@EXEC@|$DEST/yomi-game-mod-launcher.sh|" "$HERE/yomi-game-mod-launcher.desktop" > "$DESKTOP"
chmod +x "$DESKTOP"
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$(dirname "$DESKTOP")" >/dev/null 2>&1 || true
echo "Installed Yomi-Game Mod Launcher 0.1.1 to $DEST"
echo "Start it from the application menu or run: yomi-game-mod-launcher   (needs Wine >= 8, Proton or umu-launcher)"
echo "To mod a Steam/Proton game run: yomi-game-mod-launcher --steam-appid <AppID>"
