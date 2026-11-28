@echo off
rem 0.0.5 (Claude): compile-check Claude's core files with MSVC (x86 + x64) -> build\CHECK_CLAUDE_CORE.txt
setlocal EnableDelayedExpansion
cd /d "%~dp0.."
set "ROOT=%CD%"
set "LOG=%ROOT%\build\CHECK_CLAUDE_CORE.txt"
set "VS_BUILD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build"
if not exist "!VS_BUILD!\vcvars64.bat" for /d %%D in ("C:\Program Files\Microsoft Visual Studio\2022\*") do if exist "%%D\VC\Auxiliary\Build\vcvars64.bat" set "VS_BUILD=%%D\VC\Auxiliary\Build"
if not exist "%ROOT%\build\obj-check" mkdir "%ROOT%\build\obj-check"
echo ==== CHECK_CLAUDE_CORE %DATE% %TIME% ==== > "%LOG%"
set FILES="%ROOT%\src\config.cpp" "%ROOT%\src\extensions.cpp" "%ROOT%\src\archive.cpp" "%ROOT%\src\games.cpp" "%ROOT%\src\util.cpp" "%ROOT%\src\net.cpp" "%ROOT%\src\mods.cpp" "%ROOT%\src\assetmods.cpp"
set CXXFLAGS=/nologo /c /std:c++17 /utf-8 /W3 /O1 /MT /EHsc /DNDEBUG /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /DNOMINMAX /I"%ROOT%\src" /I"%ROOT%\third_party\miniz" /I"%ROOT%\third_party\lzma"
for %%A in (vcvars64 vcvarsamd64_x86) do (
  echo == %%A == >> "%LOG%"
  cmd /c ""!VS_BUILD!\%%A.bat" >nul && cl %CXXFLAGS% /Fo"%ROOT%\build\obj-check\\" %FILES%" >> "%LOG%" 2>&1
  echo EXIT %%A !ERRORLEVEL! >> "%LOG%"
)
echo ==== DONE ==== >> "%LOG%"
