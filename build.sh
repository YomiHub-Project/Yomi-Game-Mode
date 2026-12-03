#!/usr/bin/env bash
# Yomi-Game Mod Launcher - cross build script (owner: Claude)
# Builds x86 + x64 (mingw-w64 GCC) and ARM64 (llvm-mingw clang) + YomiLoader64.exe (x64).
# Usage: ./build.sh [all|x86|x64|arm64|loader]   env: LLVM_MINGW=/path/to/llvm-mingw
set -euo pipefail
cd "$(dirname "$0")"
LLVM_MINGW="${LLVM_MINGW:-/home/claude/deps/llvm-mingw}"
OUT=build
mkdir -p "$OUT"

# 0.1.0: game-specific code of the extensions (extensions.lock) -> build/ext-src/<id>/src/windows, cached by SHA-256
fetch_ext_src() {
  python3 - <<'PY'
import json, hashlib, os, urllib.request, shutil
lock = json.load(open('extensions.lock', encoding='utf-8'))
store = 'build/ext-src/_store'; os.makedirs(store, exist_ok=True)
for e in lock['extensions']:
    for f in e['files']:
        obj = os.path.join(store, f['sha256'])
        if not (os.path.isfile(obj) and hashlib.sha256(open(obj, 'rb').read()).hexdigest() == f['sha256']):
            b = urllib.request.urlopen(f"https://raw.githubusercontent.com/{e['repo']}/{e['commit']}/{f['path']}", timeout=60).read()
            assert hashlib.sha256(b).hexdigest() == f['sha256'], f['path']
            open(obj, 'wb').write(b)
        dst = os.path.join('build/ext-src', e['id'], f['path']); os.makedirs(os.path.dirname(dst), exist_ok=True); shutil.copy(obj, dst)
PY
}
fetch_ext_src || exit 1
EXT_SRC=$(ls build/ext-src/*/src/windows/*.cpp 2>/dev/null | tr '\n' ' ')
EXT_INC=$(for d in build/ext-src/*/src/windows; do printf -- '-I%s ' "$d"; done)
SRC="src/main.cpp src/ui.cpp src/games.cpp src/config.cpp src/util.cpp src/log.cpp src/net.cpp
     src/i18n.cpp src/mods.cpp src/packages.cpp src/ui_game.cpp src/ui_settings.cpp
     src/extensions.cpp src/archive.cpp src/platforms.cpp src/fps.cpp src/search.cpp src/ui_search.cpp src/pakmods.cpp src/modmenu.cpp src/assetmods.cpp src/fomod.cpp src/gbtools.cpp src/hmm.cpp src/dlbar.cpp src/hashdb.cpp src/reshade.cpp src/selftest_v7.cpp src/importers.cpp src/credits.cpp src/catalogs.cpp src/extstore.cpp src/webview.cpp third_party/qrcodegen/qrcodegen.cpp $EXT_SRC"
LZMA="7zAlloc 7zArcIn 7zBuf 7zCrc 7zCrcOpt 7zDec 7zStream Bcj2 Bra Bra86 BraIA64 CpuArch Delta Lzma2Dec LzmaDec Ppmd7 Ppmd7Dec"
CXXFLAGS="$EXT_INC -std=c++17 -Os -DNDEBUG -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 -finput-charset=UTF-8
          -ffunction-sections -fdata-sections -fno-ident -Wall -Wno-unused-function -Wno-missing-field-initializers -Wno-cast-function-type -Ithird_party/qrcodegen"
CFLAGS="-Os -DNDEBUG -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ZLIB_COMPATIBLE_NAMES -ffunction-sections -fdata-sections"
LDFLAGS="-municode -mwindows -static -s -Wl,--gc-sections"
LIBS="-lcrypt32 -lcomctl32 -lgdiplus -lwinhttp -luxtheme -ldwmapi -lshlwapi -lole32 -loleaut32 -lcomdlg32 -lshell32 -lgdi32 -luser32 -ladvapi32 -lws2_32 -liphlpapi -luuid -lkernel32"

build_app() {  # $1=arch $2=cxx $3=cc $4=windres $5=extra-ldflags
  local arch=$1 cxx=$2 cc=$3 rc=$4 extra=$5
  local obj="$OUT/obj-$arch"
  mkdir -p "$obj"
  echo "== [$arch] compiling"
  $cc $CFLAGS -c third_party/miniz/miniz_all.c -o "$obj/miniz.o"
  for l in $LZMA; do $cc -Os -DNDEBUG -D_WIN32_WINNT=0x0601 -ffunction-sections -fdata-sections -c "third_party/lzma/$l.c" -o "$obj/lz_$l.o" & done; wait
  for f in $SRC; do $cxx $CXXFLAGS -c "$f" -o "$obj/$(basename "${f%.cpp}").o" || exit 1; done   # sequential: parallel cc1plus runs out of RAM in small containers
  (cd res && $rc -O coff -i app.rc -o "../$obj/app.res.o")
  $cxx -o "$OUT/YomiGameModLauncher-$arch.exe" "$obj"/*.o $LDFLAGS $extra $LIBS
  ls -la "$OUT/YomiGameModLauncher-$arch.exe"
}

build_loader() {
  local obj="$OUT/obj-loader"; mkdir -p "$obj"
  echo "== [loader x64] compiling"
  x86_64-w64-mingw32-g++ $CXXFLAGS -c loader/yomiloader.cpp -o "$obj/yomiloader.o"
  (cd res && x86_64-w64-mingw32-windres -O coff -i loader.rc -o "../$obj/loader.res.o")
  x86_64-w64-mingw32-g++ -o "$OUT/YomiLoader64.exe" "$obj"/*.o -municode -mwindows -static -s -Wl,--gc-sections -lshell32 -luser32 -ladvapi32 -lkernel32
  ls -la "$OUT/YomiLoader64.exe"
}

what="${1:-all}"
case "$what" in
  x86)    build_app x86   i686-w64-mingw32-g++   i686-w64-mingw32-gcc   i686-w64-mingw32-windres "-static-libgcc -static-libstdc++" ;;
  x64)    build_app x64   x86_64-w64-mingw32-g++ x86_64-w64-mingw32-gcc x86_64-w64-mingw32-windres "-static-libgcc -static-libstdc++" ;;
  arm64)  PATH="$LLVM_MINGW/bin:$PATH" build_app arm64 aarch64-w64-mingw32-clang++ aarch64-w64-mingw32-clang aarch64-w64-mingw32-windres "" ;;
  loader) build_loader ;;
  all)
    "$0" x86; "$0" x64; "$0" arm64; "$0" loader ;;
esac
