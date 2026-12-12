@echo off
rem 0.1.1 (Claude): double-click -> build + selftest + packaging (Setup, MSI x3, Portable x3, appxbundle). Log: build\BUILD_LOG_0.1.1.txt
call "%~dp0..\tools_src\BUILD_WIN_0.1.1.bat" all
echo exit=%ERRORLEVEL% > "%~dp0..\build\BUILD_DONE_0.1.1.txt"
