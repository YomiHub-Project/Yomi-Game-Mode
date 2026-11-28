7-Zip standalone console executable (7zz.exe) for Yomi-Game Mod Launcher
Source   : https://github.com/ip7z/7zip
Tag      : 26.06
Commit   : d3296e39e1f1f92c7b41c0c3848e65640428d42d
License  : GNU LGPL-2.1+ (see License.txt)
Compiler : Visual Studio 2022 Build Tools (MSVC, static CRT /MT)
Build commands (from CPP\7zip\Bundles\Alone2):
  x86   : nmake NEW_COMPILER=1 MY_STATIC_LINK=1 PLATFORM=x86 MY_CONSOLE=1 SUB_SYS_VER=1 MY_SUB_SYS_VER=6.01
  x64   : nmake NEW_COMPILER=1 MY_STATIC_LINK=1 PLATFORM=x64 MY_CONSOLE=1 SUB_SYS_VER=1 MY_SUB_SYS_VER=6.01
  arm64 : nmake NEW_COMPILER=1 MY_STATIC_LINK=1 PLATFORM=arm64 MY_CONSOLE=1 NO_ASM_GNU=1
Win7 PE audit (x86/x64): Subsystem 6.01 (Windows 7), zero api-ms-win-*/ucrtbase/vcruntime imports.
All three binaries are Authenticode-signed by CN=Yomi-Project.