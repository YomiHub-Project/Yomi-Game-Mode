@echo off
rem Selftest ban portable x86 (WOW64), tu thoat
set P=%~dp0..\Output\QA\portable-x86
start "" /wait "%P%\YomiGameModLauncher.exe" --selftest --exit
echo exit=%errorlevel% > "%P%\selftest_exit.txt"
