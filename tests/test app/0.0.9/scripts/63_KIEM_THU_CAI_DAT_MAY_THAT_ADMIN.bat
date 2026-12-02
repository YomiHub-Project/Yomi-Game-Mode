@echo off
rem QA 0.0.9 tren may that (Windows Sandbox bi Smart App Control chan chung chi tu ky): MSI <-> Setup.exe chan nhau, go giu Data, appxbundle. Can 1 lan UAC.
net session >nul 2>&1 || (powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs" & exit /b)
cd /d "%~dp0..\Output"
set LOG=%~dp0install_test_009.txt
set P=C:\Program Files\Yomi-Game Mod Launcher
set K=HKLM\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher
echo === %date% %time% > "%LOG%"
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
echo ##### 0) trang thai ban dau >> "%LOG%"
reg query "%K%" /v DisplayVersion >> "%LOG%" 2>&1
if exist "%P%\uninstall.exe" ( "%P%\uninstall.exe" /S _?=%P% & echo go_nsis_cu=%errorlevel% >> "%LOG%" & timeout /t 3 >nul )
if exist "%P%\YomiGameModLauncher.exe" del /f /q "%P%\YomiGameModLauncher.exe" "%P%\uninstall.exe" >nul 2>&1
echo ##### 1) cai MSI x64 >> "%LOG%"
msiexec /i "YomiGameModLauncher-0.0.9-x64.msi" /qn /l*v "%~dp0msi1.log"
echo msi_install_exit=%errorlevel% >> "%LOG%"
type "%P%\install_source.msi" >> "%LOG%" 2>&1
echo. >> "%LOG%"
powershell -NoProfile -Command "$p=Start-Process -FilePath '%P%\YomiGameModLauncher.exe' -PassThru; Start-Sleep 15; if($p.HasExited){'app EXITED '+$p.ExitCode}else{'app RUNNING title='+(Get-Process -Id $p.Id).MainWindowTitle; Stop-Process -Id $p.Id -Force}" >> "%LOG%" 2>&1
echo ##### 2) Setup.exe de len ban MSI - phai Abort (exit 2) >> "%LOG%"
"YomiGameModLauncher-0.0.9-Setup.exe" /S
echo setup_over_msi_exit=%errorlevel% >> "%LOG%"
reg query "%K%" /v DisplayVersion >> "%LOG%" 2>&1
echo ##### 3) go MSI, Data phai con >> "%LOG%"
mkdir "%P%\Data" 2>nul
echo giu-lai> "%P%\Data\test_keep.txt"
msiexec /x "YomiGameModLauncher-0.0.9-x64.msi" /qn /l*v "%~dp0msi2.log"
echo msi_uninstall_exit=%errorlevel% >> "%LOG%"
dir /b /s "%P%" >> "%LOG%" 2>&1
del /f /q "%P%\Data\test_keep.txt" >nul 2>&1
echo ##### 4) cai Setup.exe (NSIS) >> "%LOG%"
"YomiGameModLauncher-0.0.9-Setup.exe" /S
echo setup_exit=%errorlevel% >> "%LOG%"
timeout /t 4 >nul
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
reg query "%K%" /v DisplayVersion >> "%LOG%" 2>&1
echo ##### 5) MSI de len ban NSIS - phai bi chan (1603) >> "%LOG%"
msiexec /i "YomiGameModLauncher-0.0.9-x64.msi" /qn /l*v "%~dp0msi3.log"
echo msi_over_nsis_exit=%errorlevel% >> "%LOG%"
powershell -NoProfile -Command "Select-String -Path '%~dp0msi3.log' -Pattern 'Setup.exe','LaunchCondition' -Encoding Unicode | Select-Object -First 3 | ForEach-Object { $_.Line }" >> "%LOG%" 2>&1
echo ##### 6) appxbundle >> "%LOG%"
certutil -addstore -f TrustedPeople "Yomi-Project.cer" >nul 2>&1
powershell -NoProfile -Command "Add-AppxPackage -Path '%CD%\YomiGameModLauncher-0.0.9.appxbundle' -ForceUpdateFromAnyVersion; Get-AppxPackage YomiHub.YomiGameModLauncher | Format-List Version,Architecture,Status" >> "%LOG%" 2>&1
powershell -NoProfile -Command "$e='%P%\YomiGameModLauncher.exe'; (Get-Item $e).VersionInfo.FileVersion; (Get-AuthenticodeSignature $e).Status" >> "%LOG%" 2>&1
echo === DONE %time% >> "%LOG%"
