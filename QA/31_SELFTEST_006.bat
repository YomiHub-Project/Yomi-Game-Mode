@echo off
rem QA 0.0.6: selftest Portable x64 + x86 0.0.6 -> Output\QA\selftest_006_*.txt
set O=%~dp0..\Output
cd /d "%O%\QA\portable-006-x64"
YomiGameModLauncher.exe --selftest --exit
copy /y Data\Logs\*.log "%O%\QA\selftest_006_x64.txt" >nul 2>&1
for /f "delims=" %%F in ('dir /b /o-d Data\Logs\*.log') do (findstr /C:"SELFTEST" "Data\Logs\%%F" > "%O%\QA\selftest_006_x64.txt" & goto done)
:done
echo xong> "%O%\QA\selftest_006_done.txt"
