@echo off
set L=C:\YomiQA\sandbox_msi_log.txt
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
msiexec /x "C:\YomiOutput\YomiGameModLauncher-0.0.9-x64.msi" /qn /l*v C:\YomiQA\msi_uninstall_x64.log
echo uninstall_exit=%errorlevel% >> %L%
dir /s /b "C:\Program Files\Yomi-Game Mod Launcher" >> %L% 2>&1
echo === UNINSTALL DONE >> %L%
