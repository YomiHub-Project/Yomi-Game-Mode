@echo off
rem 0.1.0 (Claude): double-click -> full Windows build (fetch ext-src, MSVC x86/x64/ARM64, sign, import audit, selftest). Log: build\BUILD_LOG_0.1.0.txt
call "%~dp0..\tools_src\BUILD_WIN_0.1.0.bat" build
echo exit=%ERRORLEVEL% > "%~dp0..\build\BUILD_DONE_0.1.0.txt"
