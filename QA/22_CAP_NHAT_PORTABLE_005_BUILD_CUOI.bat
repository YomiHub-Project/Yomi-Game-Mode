@echo off
rem QA 0.0.5 (lan 2): thay exe moi (build cuoi) vao portable-005-x64 (GIU Data) + tao portable-005b-x64 MOI TINH (kiem tra kho tu tai lan dau)
set O=%~dp0..\Output
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
taskkill /IM PlayGTAV.exe /F >nul 2>&1
timeout /t 2 >nul
if exist "%O%\QA\_unzip005b" rd /s /q "%O%\QA\_unzip005b"
powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath '%O%\YomiGameModLauncher-0.0.5-Portable-x64.zip' -DestinationPath '%O%\QA\_unzip005b'"
xcopy /e /y /q "%O%\QA\_unzip005b\YomiGameModLauncher-0.0.5-x64\*" "%O%\QA\portable-005-x64\" >nul
if not exist "%O%\QA\portable-005b-x64" mkdir "%O%\QA\portable-005b-x64"
xcopy /e /y /q "%O%\QA\_unzip005b\YomiGameModLauncher-0.0.5-x64\*" "%O%\QA\portable-005b-x64\" >nul
start "" "%O%\QA\portable-005b-x64\YomiGameModLauncher.exe"
