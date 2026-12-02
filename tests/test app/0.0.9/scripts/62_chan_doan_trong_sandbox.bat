@echo off
rem Chan doan trong Windows Sandbox: (a) app sau khi cai MSI co chay khong + log app, (b) vi sao Setup.exe tra ma la
set L=C:\YomiQA\sandbox_diag_log.txt
set P=C:\Program Files\Yomi-Game Mod Launcher
echo === %date% %time% > %L%
echo ##### 0) Tat Smart App Control CHI TRONG SANDBOX (chung chi tu ky CN=Yomi-Project bi SAC chan) >> %L%
reg query "HKLM\SYSTEM\CurrentControlSet\Control\CI\Policy" /v VerifiedAndReputablePolicyState >> %L% 2>&1
reg add "HKLM\SYSTEM\CurrentControlSet\Control\CI\Policy" /v VerifiedAndReputablePolicyState /t REG_DWORD /d 0 /f >> %L% 2>&1
CiTool.exe -r -json >> %L% 2>&1
timeout /t 5 >nul
echo ##### A) Setup.exe (NSIS) /S qua PowerShell Start-Process >> %L%
powershell -NoProfile -Command "try { $p = Start-Process -FilePath 'C:\YomiOutput\YomiGameModLauncher-0.0.9-Setup.exe' -ArgumentList '/S' -Wait -PassThru; 'exit=' + $p.ExitCode } catch { 'EXC: ' + $_.Exception.Message }" >> %L% 2>&1
copy /y "C:\YomiOutput\YomiGameModLauncher-0.0.9-Setup.exe" C:\YomiQA\_s.exe >nul
powershell -NoProfile -Command "Get-AuthenticodeSignature 'C:\YomiOutput\YomiGameModLauncher-0.0.9-Setup.exe' | Format-List Status,StatusMessage" >> %L% 2>&1
reg query "HKLM\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" /v DisplayVersion >> %L% 2>&1
reg query "HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" /v DisplayVersion >> %L% 2>&1
dir /b "%P%" >> %L% 2>&1
echo ##### B) chay app (ban NSIS neu co) >> %L%
if exist "%P%\YomiGameModLauncher.exe" (
  powershell -NoProfile -Command "$p = Start-Process -FilePath '%P%\YomiGameModLauncher.exe' -PassThru; Start-Sleep 20; if ($p.HasExited) { 'EXITED code=' + $p.ExitCode } else { 'RUNNING pid=' + $p.Id + ' title=' + (Get-Process -Id $p.Id).MainWindowTitle }" >> %L% 2>&1
)
echo ##### C) log app >> %L%
xcopy /e /i /y "%LOCALAPPDATA%\YomiGameModLauncher\Logs" C:\YomiQA\applogs >nul 2>&1
dir /b C:\YomiQA\applogs >> %L% 2>&1
powershell -NoProfile -Command "Get-WinEvent -FilterHashtable @{LogName='Application'; Level=2} -MaxEvents 10 -ErrorAction SilentlyContinue | Format-List TimeCreated,ProviderName,Message" >> %L% 2>&1
echo ##### D) go NSIS, cai MSI, chay app ban MSI >> %L%
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
if exist "%P%\uninstall.exe" "%P%\uninstall.exe" /S _?=%P%
timeout /t 3 >nul
rd /s /q "%P%" 2>nul
msiexec /i "C:\YomiOutput\YomiGameModLauncher-0.0.9-x64.msi" /qn
echo msi_exit=%errorlevel% >> %L%
powershell -NoProfile -Command "$p = Start-Process -FilePath '%P%\YomiGameModLauncher.exe' -PassThru; Start-Sleep 20; if ($p.HasExited) { 'EXITED code=' + $p.ExitCode } else { 'RUNNING pid=' + $p.Id + ' title=' + (Get-Process -Id $p.Id).MainWindowTitle }" >> %L% 2>&1
echo ##### E) Setup.exe de len ban MSI - phai Abort >> %L%
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
powershell -NoProfile -Command "$p = Start-Process -FilePath 'C:\YomiOutput\YomiGameModLauncher-0.0.9-Setup.exe' -ArgumentList '/S' -Wait -PassThru; 'setup_over_msi exit=' + $p.ExitCode + ' (mong doi 2 = Abort)'" >> %L% 2>&1
type "%P%\install_source.msi" >> %L% 2>&1
xcopy /e /i /y "%LOCALAPPDATA%\YomiGameModLauncher\Logs" C:\YomiQA\applogs >nul 2>&1
echo === DONE %time% >> %L%
