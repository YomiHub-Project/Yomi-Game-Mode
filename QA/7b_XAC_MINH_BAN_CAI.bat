@echo off
rem Thu thap bang chung chay ban MSIX + ban cai dat
set OUT=%~dp0verify_installed.txt
echo === %date% %time% > "%OUT%"
powershell -NoProfile -Command "Get-Process YomiGameModLauncher -ErrorAction SilentlyContinue | Format-List Id,Path,MainWindowTitle,StartTime; Get-AppxPackage YomiHub.YomiGameModLauncher | Format-List Name,Version,Architecture,SignatureKind,Status" >> "%OUT%" 2>&1
echo --- MSIX log --- >> "%OUT%"
type "%LOCALAPPDATA%\Packages\YomiHub.YomiGameModLauncher_s2nzpqhm4qvqm\LocalCache\Local\YomiGameModLauncher\Logs\*.log" >> "%OUT%" 2>&1
echo --- Installed (Setup.exe) log --- >> "%OUT%"
type "%LOCALAPPDATA%\YomiGameModLauncher\Logs\*.log" >> "%OUT%" 2>&1
echo --- Start menu --- >> "%OUT%"
dir /b "%ProgramData%\Microsoft\Windows\Start Menu\Programs\Yomi-Game Mod Launcher" >> "%OUT%" 2>&1
reg query "HKLM\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" /v DisplayVersion >> "%OUT%" 2>&1
echo === DONE >> "%OUT%"
