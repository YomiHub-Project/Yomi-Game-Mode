@echo off
rem QA 0.0.9: gia lap The Witcher 3 (bin\x64\witcher3.exe) va cslol-manager.exe (ban sao charmap.exe vo hai) de thu extension w3 + lol
set D=%~dp0..\Output\QA\fakegame
set W=%D%\The Witcher 3 Wild Hunt
if not exist "%W%\bin\x64" mkdir "%W%\bin\x64"
if not exist "%W%\mods" mkdir "%W%\mods"
if not exist "%W%\dlc" mkdir "%W%\dlc"
copy /y "%WINDIR%\System32\charmap.exe" "%W%\bin\x64\witcher3.exe" >nul
set C=%D%\cslol-manager
if not exist "%C%\installed" mkdir "%C%\installed"
copy /y "%WINDIR%\System32\charmap.exe" "%C%\cslol-manager.exe" >nul
for %%L in (en-US vi-VN) do if exist "%WINDIR%\System32\%%L\charmap.exe.mui" (
  if not exist "%W%\bin\x64\%%L" mkdir "%W%\bin\x64\%%L"
  copy /y "%WINDIR%\System32\%%L\charmap.exe.mui" "%W%\bin\x64\%%L\witcher3.exe.mui" >nul
  if not exist "%C%\%%L" mkdir "%C%\%%L"
  copy /y "%WINDIR%\System32\%%L\charmap.exe.mui" "%C%\%%L\cslol-manager.exe.mui" >nul
)
dir /s /b "%D%" > "%~dp0..\Output\QA\fakegame_009.txt"
