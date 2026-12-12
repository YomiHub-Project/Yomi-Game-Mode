@echo off
rem QA 0.0.3: gia lap tien trinh game GenshinImpact.exe (ban sao charmap.exe vo hai + MUI) de thu F10 + phim nong preset
set D=%~dp0..\Output\QA\fakegame\GI
if not exist "%D%" mkdir "%D%"
copy /y "%WINDIR%\System32\charmap.exe" "%D%\GenshinImpact.exe" >nul
for %%L in (en-US vi-VN) do if exist "%WINDIR%\System32\%%L\charmap.exe.mui" (
  if not exist "%D%\%%L" mkdir "%D%\%%L"
  copy /y "%WINDIR%\System32\%%L\charmap.exe.mui" "%D%\%%L\GenshinImpact.exe.mui" >nul
)
start "" "%D%\GenshinImpact.exe"
