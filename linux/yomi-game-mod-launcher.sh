#!/usr/bin/env bash
# Yomi-Game Mod Launcher — Linux launcher (0.1.0)
# The launcher is a native Windows (Win32) app. On Linux it runs through Wine or Proton, ideally in the SAME prefix
# as the game, so 3Dmigoto (GIMI/SRMI/ZZMI/WWMI/...) can hook the game exactly like on Windows (same model as
# XXMI Launcher on Linux). Asset-mod games (Blue Archive, PGR, Aether Gazer, Seven Deadly Sins) only need file access.
#
# Usage: yomi-game-mod-launcher [options] [-- launcher args]
#   --steam-appid ID   use the Proton prefix of Steam game ID (steamapps/compatdata/ID/pfx) and the newest Proton
#   --prefix DIR       use this Wine prefix (default: $XDG_DATA_HOME/yomi-game-mod-launcher/prefix)
#   --wine PATH        use this wine binary (default: $YOMI_WINE, then Proton, then umu-run, then wine in PATH)
#   --print-config     print the detected configuration and exit
#   --version | --help
# Everything after the options (or after --) is passed to YomiGameModLauncher.exe (e.g. --selftest --exit).
set -euo pipefail

YOMI_VERSION="0.1.0"
SELF="$(readlink -f "${BASH_SOURCE[0]}")"
HERE="$(dirname "$SELF")"
DATA_HOME="${XDG_DATA_HOME:-$HOME/.local/share}/yomi-game-mod-launcher"

die()  { echo "yomi-game-mod-launcher: $*" >&2; exit 1; }
info() { echo "[yomi] $*" >&2; }

# ---------------------------------------------------------------- locate the Windows app (portable build)
find_bundled_app() {
    local d
    for d in "$HERE/app" "$HERE/../share/yomi-game-mod-launcher/app" "$HERE/../app"; do
        [ -f "$d/YomiGameModLauncher.exe" ] && { readlink -f "$d"; return 0; }
    done
    return 1
}

# The app keeps its data next to the exe (portable.txt). AppImage/system folders are read-only, so the app is
# copied once per version into $DATA_HOME/app (user data in $DATA_HOME/app/Data survives updates).
prepare_app_dir() {
    local src="$1" dst="$DATA_HOME/app"
    # writable install (tar.gz / install.sh) -> run in place; AppImage or read-only folder -> per-user copy
    if [ -z "${APPIMAGE:-}" ] && [ -w "$src" ]; then echo "$src"; return; fi
    local have=""
    [ -f "$dst/VERSION" ] && have="$(cat "$dst/VERSION")"
    if [ "$have" != "$YOMI_VERSION" ]; then
        info "copying launcher $YOMI_VERSION to $dst"
        mkdir -p "$dst"
        # copy the program (files AND sub-folders 7z/, docs/, tools/ since 0.0.5) but never the user's Data/ folder.
        # 0.0.8 fix: 0.0.5-0.0.7 copied top-level files only, so AppImage users had no bundled 7-Zip / FPS unlocker / guide.
        local e
        for e in "$src"/* ; do
            [ -e "$e" ] || continue
            [ "$(basename "$e")" = "Data" ] && continue
            cp -rf "$e" "$dst/"
        done
        echo "$YOMI_VERSION" > "$dst/VERSION"
    fi
    echo "$dst"
}

# ---------------------------------------------------------------- Steam / Proton discovery
steam_roots() {
    local r
    for r in "$HOME/.local/share/Steam" "$HOME/.steam/steam" "$HOME/.steam/root" \
             "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam" "$HOME/snap/steam/common/.local/share/Steam"; do
        [ -d "$r/steamapps" ] && readlink -f "$r"
    done | awk '!seen[$0]++'
}
steam_libraries() {
    local root vdf
    while IFS= read -r root; do
        echo "$root"
        vdf="$root/steamapps/libraryfolders.vdf"
        [ -f "$vdf" ] && sed -n 's/^[[:space:]]*"path"[[:space:]]*"\(.*\)"[[:space:]]*$/\1/p' "$vdf"
    done < <(steam_roots) | awk '!seen[$0]++'
}
find_proton_wine() {   # newest Proton / GE-Proton: prints path to its wine binary
    local cand=() lib d w
    while IFS= read -r lib; do
        for d in "$lib"/steamapps/common/Proton* ; do [ -d "$d" ] && cand+=("$d"); done
    done < <(steam_libraries)
    while IFS= read -r root; do
        for d in "$root"/compatibilitytools.d/*/ ; do [ -d "$d" ] && cand+=("${d%/}"); done
    done < <(steam_roots)
    [ ${#cand[@]} -eq 0 ] && return 1
    # folder names contain spaces ("Proton 9.0 (Beta)") -> read line by line, newest version first
    while IFS= read -r d; do
        for w in "$d/files/bin/wine" "$d/dist/bin/wine"; do
            [ -x "$w" ] && { echo "$w"; return 0; }
        done
    done < <(printf '%s\n' "${cand[@]}" | sort -V -r)
    return 1
}
compatdata_prefix() {  # $1 = appid
    local lib
    while IFS= read -r lib; do
        [ -d "$lib/steamapps/compatdata/$1/pfx" ] && { echo "$lib/steamapps/compatdata/$1/pfx"; return 0; }
    done < <(steam_libraries)
    return 1
}

# ---------------------------------------------------------------- options
WINE_BIN="${YOMI_WINE:-}"
PREFIX="${YOMI_PREFIX:-}"
APPID=""
PRINT=0
ARGS=()
while [ $# -gt 0 ]; do
    case "$1" in
        --steam-appid) [ $# -ge 2 ] || die "--steam-appid needs a value"; APPID="$2"; shift 2 ;;
        --prefix)      [ $# -ge 2 ] || die "--prefix needs a value"; PREFIX="$2"; shift 2 ;;
        --wine)        [ $# -ge 2 ] || die "--wine needs a value"; WINE_BIN="$2"; shift 2 ;;
        --print-config) PRINT=1; shift ;;
        --version)     echo "Yomi-Game Mod Launcher $YOMI_VERSION (Linux, Wine/Proton)"; exit 0 ;;
        -h|--help)     sed -n '2,15p' "$SELF" | sed 's/^# \{0,1\}//'; exit 0 ;;
        --)            shift; ARGS+=("$@"); break ;;
        *)             ARGS+=("$1"); shift ;;
    esac
done
[ -n "$APPID" ] && ! [[ "$APPID" =~ ^[0-9]+$ ]] && die "invalid Steam app id: $APPID"

APP_SRC="$(find_bundled_app)" || die "YomiGameModLauncher.exe not found next to $SELF"
APP_DIR="$(prepare_app_dir "$APP_SRC")"
EXE="$APP_DIR/YomiGameModLauncher.exe"

# ---------------------------------------------------------------- choose prefix + wine
USE_UMU=0
if [ -n "$APPID" ]; then
    PREFIX="$(compatdata_prefix "$APPID")" || die "Steam prefix for app $APPID not found (run the game once with Proton first)"
    [ -z "$WINE_BIN" ] && { WINE_BIN="$(find_proton_wine)" || die "no Proton installation found; use --wine"; }
fi
[ -z "$PREFIX" ] && PREFIX="$DATA_HOME/prefix"
if [ -z "$WINE_BIN" ]; then
    if command -v wine >/dev/null 2>&1; then WINE_BIN="$(command -v wine)"
    elif command -v umu-run >/dev/null 2>&1; then USE_UMU=1; WINE_BIN="$(command -v umu-run)"
    elif W="$(find_proton_wine)"; then WINE_BIN="$W"
    else die "Wine not found. Install wine (>= 8), Proton (Steam) or umu-launcher, or pass --wine /path/to/wine"; fi
fi
[ -x "$WINE_BIN" ] || die "not executable: $WINE_BIN"

if [ "$PRINT" = 1 ]; then
    echo "version=$YOMI_VERSION"
    echo "app=$EXE"
    echo "prefix=$PREFIX"
    echo "wine=$WINE_BIN"
    echo "umu=$USE_UMU"
    echo "steam_libraries=$(steam_libraries | paste -sd ':' -)"
    exit 0
fi

mkdir -p "$PREFIX"
export WINEPREFIX="$PREFIX"
export WINEDEBUG="${WINEDEBUG:--all}"
# 3Dmigoto needs Wine's built-in d3d11 to be replaced only inside the game folder; the launcher itself needs nothing.
info "prefix: $PREFIX"
info "wine:   $WINE_BIN"
cd "$APP_DIR"
if [ "$USE_UMU" = 1 ]; then
    export GAMEID="${GAMEID:-umu-default}"
    exec "$WINE_BIN" "$EXE" "${ARGS[@]+"${ARGS[@]}"}"
fi
exec "$WINE_BIN" "$EXE" "${ARGS[@]+"${ARGS[@]}"}"
