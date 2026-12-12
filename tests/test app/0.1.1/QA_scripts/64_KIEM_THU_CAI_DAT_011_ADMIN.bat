@echo off
rem QA 0.1.1 (Claude): cai/go that tren may: Setup.exe (im lang) -> kiem tra -> go; MSI x64 -> kiem tra -> go; appxbundle -> kiem tra. Can 1 lan UAC.
net session >nul 2>&1 || (powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs" & exit /b)
cd /d "%~dp0..\Output"
set LOG=%~dp0install_log_011.txt
set PF=C:\Program Files\Yomi-Game Mod Launcher
echo === START %date% %time% > "%LOG%"
taskkill /IM YomiGameModLauncher.exe /F >>"%LOG%" 2>&1
echo --- [1] Setup.exe /S >> "%LOG%"
start /wait "" "YomiGameModLauncher-0.1.1-Setup.exe" /S
echo setup_exit=%errorlevel% >> "%LOG%"
timeout /t 3 >nul
powershell -NoProfile -Command "$e='%PF%\YomiGameModLauncher.exe'; if(Test-Path $e){'INSTALLED_SETUP OK'; (Get-Item $e).VersionInfo.ProductVersion; (Get-AuthenticodeSignature $e).Status; Test-Path '%PF%\WebView2Loader.dll'}else{'INSTALLED_SETUP MISSING'}" >>"%LOG%" 2>&1
start /wait "" "%PF%\YomiGameModLauncher.exe" --selftest --exit
echo selftest_setup_exit=%errorlevel% >> "%LOG%"
start /wait "" "%PF%\Uninstall.exe" /S _?=%PF%
echo uninstall_setup_exit=%errorlevel% >> "%LOG%"
del /f /q "%PF%\Uninstall.exe" >nul 2>&1
rd "%PF%" >nul 2>&1
timeout /t 3 >nul
reg query "HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" >nul 2>&1 && echo SETUP_REG_STILL_PRESENT >> "%LOG%" || echo SETUP_REG_REMOVED >> "%LOG%"
if exist "%PF%\YomiGameModLauncher.exe" (echo SETUP_EXE_STILL_PRESENT >> "%LOG%") else (echo SETUP_EXE_REMOVED >> "%LOG%")
echo --- [2] MSI x64 >> "%LOG%"
msiexec /i "%CD%\YomiGameModLauncher-0.1.1-x64.msi" /qn /norestart /l*v "%~dp0msi_install_011.log"
echo msi_install_exit=%errorlevel% >> "%LOG%"
powershell -NoProfile -Command "$e='%PF%\YomiGameModLauncher.exe'; if(Test-Path $e){'INSTALLED_MSI OK'; (Get-Item $e).VersionInfo.ProductVersion; (Get-AuthenticodeSignature $e).Status}else{'INSTALLED_MSI MISSING'}" >>"%LOG%" 2>&1
start /wait "" "%PF%\YomiGameModLauncher.exe" --selftest --exit
echo selftest_msi_exit=%errorlevel% >> "%LOG%"
msiexec /x "%CD%\YomiGameModLauncher-0.1.1-x64.msi" /qn /norestart
echo msi_uninstall_exit=%errorlevel% >> "%LOG%"
if exist "%PF%\YomiGameModLauncher.exe" (echo MSI_EXE_STILL_PRESENT >> "%LOG%") else (echo MSI_EXE_REMOVED >> "%LOG%")
echo --- [3] appxbundle >> "%LOG%"
certutil -addstore -f TrustedPeople "Yomi-Project.cer" >>"%LOG%" 2>&1
powershell -NoProfile -Command "Add-AppxPackage -Path '%CD%\YomiGameModLauncher-0.1.1.appxbundle' -ForceUpdateFromAnyVersion; Get-AppxPackage YomiHub.YomiGameModLauncher | Format-List Name,Version,Architecture,Status" >>"%LOG%" 2>&1
echo === DONE %date% %time% >> "%LOG%"
