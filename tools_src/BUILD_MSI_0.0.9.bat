@echo off
rem Yomi-Game Mod Launcher 0.0.9 - build only the 3 MSI packages from the Portable zips already in Output\ (log: build\BUILD_MSI_LOG_0.0.9.txt)
cd /d "%~dp0.."
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0make_msi_0.0.9.ps1" -Root "%CD%" > "%CD%\build\BUILD_MSI_LOG_0.0.9.txt" 2>&1
echo MSI_DONE exit=%ERRORLEVEL% >> "%CD%\build\BUILD_MSI_LOG_0.0.9.txt"
