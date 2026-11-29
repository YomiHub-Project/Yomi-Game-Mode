@echo off
rem QA 0.0.5: giai nen ban Portable x64 0.0.5 (zip phat hanh) vao thu muc MOI Output\QA\portable-005-x64 (chua co Data, chua co extension)
set O=%~dp0..\Output
set P=%O%\QA\portable-005-x64
if exist "%P%\YomiGameModLauncher.exe" (echo Da co %P% - giu nguyen & goto run)
mkdir "%P%" 2>nul
powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath '%O%\YomiGameModLauncher-0.0.5-Portable-x64.zip' -DestinationPath '%O%\QA\_unzip005'"
xcopy /e /y /q "%O%\QA\_unzip005\YomiGameModLauncher-0.0.5-x64\*" "%P%\" >nul
:run
dir /b "%P%"
start "" "%P%\YomiGameModLauncher.exe"
