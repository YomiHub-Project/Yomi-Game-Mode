@echo off
chcp 65001 >nul
set T=%~dp0..\Output\QA\_tardebug
mkdir "%T%" 2>nul
cd /d "%~dp0..\Output\QA\testmods_005"
echo ==== 1 unicode name ==== > "%T%\log.txt"
"%SystemRoot%\System32\tar.exe" -xf "Skin GTA - Banshee đỏ.tar.gz" -C "%T%" >> "%T%\log.txt" 2>&1
echo EXIT %ERRORLEVEL% >> "%T%\log.txt"
copy /y "Skin GTA - Banshee đỏ.tar.gz" "%T%\ascii.tar.gz" >nul
echo ==== 2 ascii name ==== >> "%T%\log.txt"
"%SystemRoot%\System32\tar.exe" -xf "%T%\ascii.tar.gz" -C "%T%\out2" >> "%T%\log.txt" 2>&1
echo EXIT %ERRORLEVEL% >> "%T%\log.txt"
mkdir "%T%\out3" 2>nul
echo ==== 3 ascii name existing dir ==== >> "%T%\log.txt"
"%SystemRoot%\System32\tar.exe" -xf "%T%\ascii.tar.gz" -C "%T%\out3" >> "%T%\log.txt" 2>&1
echo EXIT %ERRORLEVEL% >> "%T%\log.txt"
"%SystemRoot%\System32\tar.exe" --version >> "%T%\log.txt" 2>&1
dir /s /b "%T%" >> "%T%\log.txt"
