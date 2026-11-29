@echo off
rem QA 0.0.4: gia lap game asset Blue Archive (ban sao charmap.exe vo hai + MUI) + tep goc BlueArchive_Data\StreamingAssets\{a,b}.bundle
set D=%~dp0..\Output\QA\fakegame\BlueArchive
if not exist "%D%" mkdir "%D%"
copy /y "%WINDIR%\System32\charmap.exe" "%D%\BlueArchive.exe" >nul
for %%L in (en-US vi-VN) do if exist "%WINDIR%\System32\%%L\charmap.exe.mui" (
  if not exist "%D%\%%L" mkdir "%D%\%%L"
  copy /y "%WINDIR%\System32\%%L\charmap.exe.mui" "%D%\%%L\BlueArchive.exe.mui" >nul
)
echo Da tao game gia lap: %D%\BlueArchive.exe
dir /s /b "%D%\BlueArchive_Data"
type "%D%\BlueArchive_Data\StreamingAssets\a.bundle"
timeout /t 5
