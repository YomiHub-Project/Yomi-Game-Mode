@echo off
rem 0.1.0 (Claude): MSVC syntax check of Claude's files (x64 + x86). Log: build\CHECK_CLAUDE_0.1.0.txt
setlocal EnableDelayedExpansion
cd /d "%~dp0.."
set "ROOT=%CD%"
set "LOG=%ROOT%\build\CHECK_CLAUDE_0.1.0.txt"
if not exist "%ROOT%\build" mkdir "%ROOT%\build"
set "VS_BUILD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build"
if not exist "!VS_BUILD!\vcvars64.bat" for /d %%D in ("C:\Program Files\Microsoft Visual Studio\2022\*") do if exist "%%D\VC\Auxiliary\Build\vcvars64.bat" set "VS_BUILD=%%D\VC\Auxiliary\Build"
if not exist build\ext-src\gi\src\windows\gi41_table.inc powershell -NoProfile -ExecutionPolicy Bypass -File tools_src\fetch_ext_src.ps1 -Root "%ROOT%" >> "%LOG%" 2>&1
set FILES=src\extstore.cpp src\extensions.cpp src\main.cpp src\catalogs.cpp src\fps.cpp src\hashdb.cpp src\modmenu.cpp src\gbtools.cpp src\games.cpp src\ui_settings.cpp src\ui_game.cpp
echo ==== CHECK_CLAUDE_0.1.0 %DATE% %TIME% ==== > "%LOG%"
for %%A in (vcvars64.bat vcvarsamd64_x86.bat) do (
  echo == %%A == >> "%LOG%"
  cmd /c ""!VS_BUILD!\%%A" >nul && cl /nologo /Zs /std:c++17 /utf-8 /W3 /EHsc /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /DNOMINMAX /I src /I third_party\miniz /I third_party\lzma /I third_party\qrcodegen /I third_party\webview2\include /I build\ext-src\gi\src\windows %FILES%" >> "%LOG%" 2>&1
  if errorlevel 1 (echo [FAIL] %%A >> "%LOG%") else (echo [OK] %%A >> "%LOG%")
)
echo ==== DONE ==== >> "%LOG%"
