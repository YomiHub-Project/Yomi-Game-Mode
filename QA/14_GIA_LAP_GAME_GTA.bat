@echo off
rem QA 0.0.5: gia lap game GTA V (ban sao charmap.exe vo hai + MUI) - PlayGTAV.exe, GTA5.exe + tep goc x64\vehicles\banshee.ytd ...
set D=%~dp0..\Output\QA\fakegame\GTAV
if not exist "%D%" mkdir "%D%"
for %%E in (PlayGTAV GTA5) do (
  copy /y "%WINDIR%\System32\charmap.exe" "%D%\%%E.exe" >nul
  for %%L in (en-US vi-VN) do if exist "%WINDIR%\System32\%%L\charmap.exe.mui" (
    if not exist "%D%\%%L" mkdir "%D%\%%L"
    copy /y "%WINDIR%\System32\%%L\charmap.exe.mui" "%D%\%%L\%%E.exe.mui" >nul
  )
)
echo Da tao game GTA V gia lap: %D%
dir /s /b "%D%\x64" "%D%\update"
for /r "%D%\x64" %%F in (*.ytd) do (echo --- %%F & type "%%F")
timeout /t 8
