@echo off
rem Cai dat ban Setup.exe (im lang) + chung chi Yomi-Project + .appxbundle. Can quyen Administrator (UAC).
net session >nul 2>&1 || (powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs" & exit /b)
cd /d "%~dp0..\Output"
set LOG=%~dp0install_log.txt
echo === %date% %time% > "%LOG%"
taskkill /IM YomiGameModLauncher.exe /F >>"%LOG%" 2>&1
"YomiGameModLauncher-0.0.5.1-Setup.exe" /S
echo setup_exit=%errorlevel% >> "%LOG%"
timeout /t 3 >nul
certutil -addstore -f Root "Yomi-Project.cer" >>"%LOG%" 2>&1
certutil -addstore -f TrustedPublisher "Yomi-Project.cer" >>"%LOG%" 2>&1
certutil -addstore -f TrustedPeople "Yomi-Project.cer" >>"%LOG%" 2>&1
powershell -NoProfile -Command "Get-AppxPackage YomiHub.YomiGameModLauncher | Where-Object Publisher -ne 'CN=Yomi-Project' | Remove-AppxPackage; Add-AppxPackage -Path '%CD%\YomiGameModLauncher-0.0.5.1.appxbundle'; Get-AppxPackage YomiHub.YomiGameModLauncher | Format-List Name,Publisher,Version,Architecture,InstallLocation,Status" >>"%LOG%" 2>&1
reg query "HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" >>"%LOG%" 2>&1
dir /s /b "C:\Program Files\Yomi-Game Mod Launcher" >>"%LOG%" 2>&1
echo === DONE >> "%LOG%"
