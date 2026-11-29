@echo off
rem QA 0.0.7: cai Setup 0.0.7 (im lang, nang cap tu 0.0.6) + chung chi + appxbundle 0.0.7. Can UAC (chu du an bam).
net session >nul 2>&1 || (powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs" & exit /b)
cd /d "%~dp0..\Output"
set LOG=%~dp0install_log_007.txt
echo === %date% %time% > "%LOG%"
taskkill /IM YomiGameModLauncher.exe /F >>"%LOG%" 2>&1
"YomiGameModLauncher-0.0.7-Setup.exe" /S
echo setup_exit=%errorlevel% >> "%LOG%"
timeout /t 3 >nul
certutil -addstore -f Root "Yomi-Project.cer" >>"%LOG%" 2>&1
certutil -addstore -f TrustedPeople "Yomi-Project.cer" >>"%LOG%" 2>&1
powershell -NoProfile -Command "Add-AppxPackage -Path '%CD%\YomiGameModLauncher-0.0.7.appxbundle' -ForceUpdateFromAnyVersion; Get-AppxPackage YomiHub.YomiGameModLauncher | Format-List Name,Publisher,Version,Architecture,Status,InstallLocation" >>"%LOG%" 2>&1
powershell -NoProfile -Command "$e='C:\Program Files\Yomi-Game Mod Launcher\YomiGameModLauncher.exe'; (Get-Item $e).VersionInfo | Format-List FileVersion,ProductVersion,CompanyName; Get-AuthenticodeSignature $e | Format-List Status,SignerCertificate; $f='C:\Program Files\Yomi-Game Mod Launcher\tools\FpsUnlock\unlockfps.exe'; Get-Item $f | Format-List FullName,Length; Get-AuthenticodeSignature $f | Format-List Status" >>"%LOG%" 2>&1
reg query "HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" >>"%LOG%" 2>&1
reg query "HKLM\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" >>"%LOG%" 2>&1
echo === DONE >> "%LOG%"
