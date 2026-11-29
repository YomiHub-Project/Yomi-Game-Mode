@echo off
rem 0.0.7: tai ma nguon GB 16433 (gifixversion72.zip) + GB 23016 (arknights_download_tool.7z) bang trinh duyet Coc Coc (theo yeu cau chu du an)
set CC=C:\Program Files\CocCoc\Browser\Application\browser.exe
set DST=D:\A.I Project\Agent Download\gb_0.0.7
if not exist "%DST%" mkdir "%DST%"
set LOG=%DST%\tai_log.txt
echo === %date% %time% > "%LOG%"
start "" "%CC%" "https://gamebanana.com/dl/1878920"
timeout /t 8 >nul
start "" "%CC%" "https://gamebanana.com/dl/1723973"
for /l %%i in (1,1,30) do (
  if exist "%USERPROFILE%\Downloads\gifixversion72.zip" if exist "%USERPROFILE%\Downloads\arknights_download_tool.7z" goto move
  timeout /t 2 >nul
)
:move
for %%F in (gifixversion72.zip arknights_download_tool.7z) do (
  if exist "%USERPROFILE%\Downloads\%%F" (copy /y "%USERPROFILE%\Downloads\%%F" "%DST%\%%F" >> "%LOG%" & echo OK %%F >> "%LOG%") else (echo THIEU %%F >> "%LOG%")
)
dir "%DST%" >> "%LOG%"
