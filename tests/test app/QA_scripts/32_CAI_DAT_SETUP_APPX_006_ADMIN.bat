@echo off
rem QA 0.0.6: cai Setup 0.0.6 (im lang) + chung chi + appxbundle 0.0.6. Can UAC.
net session >nul 2>&1 || (powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs" & exit /b)
cd /d "%~dp0..\Output"
set LOG=%~dp0install_log_006.txt
echo === %date% %time% > "%LOG%"
taskkill /IM YomiGameModLauncher.exe /F >>"%LOG%" 2>&1
"YomiGameModLauncher-0.0.6-Setup.exe" /S
echo setup_exit=%errorlevel% >> "%LOG%"
timeout /t 3 >nul
certutil -addstore -f Root "Yomi-Project.cer" >>"%LOG%" 2>&1
certutil -addstore -f TrustedPeople "Yomi-Project.cer" >>"%LOG%" 2>&1
powershell -NoProfile -Command "Add-AppxPackage -Path '%CD%\YomiGameModLauncher-0.0.6.appxbundle'; Get-AppxPackage YomiHub.YomiGameModLauncher | Format-List Name,Publisher,Version,Architecture,Status" >>"%LOG%" 2>&1
powershell -NoProfile -Command "(Get-Item 'C:\Program Files\Yomi-Game Mod Launcher\YomiGameModLauncher.exe').VersionInfo | Format-List FileVersion,ProductVersion; Get-AuthenticodeSignature 'C:\Program Files\Yomi-Game Mod Launcher\YomiGameModLauncher.exe' | Format-List Status,SignerCertificate" >>"%LOG%" 2>&1
reg query "HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" >>"%LOG%" 2>&1
echo === DONE >> "%LOG%"
