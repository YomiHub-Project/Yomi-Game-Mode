@echo off
rem Chay trong Windows Sandbox (Windows sach, quyen admin). Ket qua: C:\YomiQA (= Output\QA\sandbox tren may that).
set L=C:\YomiQA\sandbox_msi_log.txt
set P=C:\Program Files\Yomi-Game Mod Launcher
echo === %date% %time% > %L%
ver >> %L%
echo ##### 1) Cai MSI x64 tren Windows sach >> %L%
msiexec /i "C:\YomiOutput\YomiGameModLauncher-0.0.9-x64.msi" /qn /l*v C:\YomiQA\msi_install_x64.log
echo install_exit=%errorlevel% >> %L%
dir /s /b "%P%" >> %L% 2>&1
echo marker: >> %L%
type "%P%\install_source.msi" >> %L% 2>&1
echo. >> %L%
dir /b "%PUBLIC%\Desktop\*.lnk" "%ProgramData%\Microsoft\Windows\Start Menu\Programs\Yomi-Game Mod Launcher" >> %L% 2>&1
powershell -NoProfile -Command "Get-ItemProperty HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\* | Where-Object DisplayName -like 'Yomi*' | Format-List DisplayName,DisplayVersion,Publisher,InstallLocation; (Get-Item '%P%\YomiGameModLauncher.exe').VersionInfo | Format-List FileVersion,CompanyName; Get-AuthenticodeSignature '%P%\YomiGameModLauncher.exe' | Format-List Status,SignerCertificate" >> %L% 2>&1
start "" "%P%\YomiGameModLauncher.exe"
timeout /t 25 >nul
powershell -NoProfile -Command "Get-Process YomiGameModLauncher -ErrorAction SilentlyContinue | Format-List Id,MainWindowTitle,WorkingSet64" >> %L% 2>&1
echo ##### 1b) Cai lai cung phien ban (MajorUpgrade, AllowSameVersionUpgrades) >> %L%
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
mkdir "%P%\Data" 2>nul
echo giu-lai > "%P%\Data\test_keep.txt"
msiexec /x "C:\YomiOutput\YomiGameModLauncher-0.0.9-x64.msi" /qn /l*v C:\YomiQA\msi_uninstall_x64.log
echo uninstall_exit=%errorlevel% >> %L%
dir /s /b "%P%" >> %L% 2>&1
echo ##### 2) Cai Setup.exe (NSIS) roi thu cai MSI - phai bi chan >> %L%
"C:\YomiOutput\YomiGameModLauncher-0.0.9-Setup.exe" /S
echo setup_exit=%errorlevel% >> %L%
timeout /t 5 >nul
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
msiexec /i "C:\YomiOutput\YomiGameModLauncher-0.0.9-x64.msi" /qn /l*v C:\YomiQA\msi_block_x64.log
echo msi_over_nsis_exit=%errorlevel% (mong doi 1603) >> %L%
findstr /i /c:"Setup.exe edition" C:\YomiQA\msi_block_x64.log >> %L% 2>&1
echo ##### 3) Go NSIS, cai MSI, roi chay Setup.exe - Setup phai tu choi >> %L%
"%P%\uninstall.exe" /S _?=%P%
timeout /t 5 >nul
reg query "HKLM\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" >> %L% 2>&1
rd /s /q "%P%" 2>nul
msiexec /i "C:\YomiOutput\YomiGameModLauncher-0.0.9-x64.msi" /qn /l*v C:\YomiQA\msi_install2_x64.log
echo install2_exit=%errorlevel% >> %L%
"C:\YomiOutput\YomiGameModLauncher-0.0.9-Setup.exe" /S
echo setup_over_msi_exit=%errorlevel% (mong doi khac 0, Setup bi Abort) >> %L%
type "%P%\install_source.msi" >> %L% 2>&1
reg query "HKLM\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" >> %L% 2>&1
echo === DONE %time% >> %L%
