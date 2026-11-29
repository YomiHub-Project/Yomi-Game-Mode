@echo off
rem Yomi-Game Mod Launcher 0.0.5.1 - Windows native build + import audit + selftest + packaging
rem Usage: tools_src\BUILD_WIN_0.0.5.1.bat [build|package|all]
setlocal EnableDelayedExpansion
cd /d "%~dp0.."
set "ROOT=%CD%"
set "LOG=%ROOT%\build\BUILD_LOG_0.0.5.1.txt"
set "MODE=%~1"
if "%MODE%"=="" set "MODE=all"

if not exist "%ROOT%\build" mkdir "%ROOT%\build"
if not exist "%ROOT%\Output" mkdir "%ROOT%\Output"

set "VS_BUILD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build"
if not exist "!VS_BUILD!\vcvars64.bat" for /d %%D in ("C:\Program Files\Microsoft Visual Studio\2022\*") do if exist "%%D\VC\Auxiliary\Build\vcvars64.bat" set "VS_BUILD=%%D\VC\Auxiliary\Build"

set "OBJDUMP=D:\yhmingw64\bin\objdump.exe"
where objdump >nul 2>&1 && for /f "delims=" %%P in ('where objdump') do set "OBJDUMP=%%P"

powershell -NoProfile -ExecutionPolicy Bypass -File "%ROOT%\tools_src\build_win_impl.ps1" -Root "%ROOT%" -Mode "%MODE%" -VsBuild "!VS_BUILD!" -Objdump "!OBJDUMP!" > "%LOG%" 2>&1
exit /b %ERRORLEVEL%
