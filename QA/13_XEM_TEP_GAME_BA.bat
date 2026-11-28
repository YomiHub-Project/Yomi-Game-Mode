@echo off
rem QA 0.0.4: in noi dung tep game gia lap Blue Archive (kiem chung bat/tat mod asset)
set D=%~dp0..\Output\QA\fakegame\BlueArchive\BlueArchive_Data\StreamingAssets
echo ===== %D%
for %%F in ("%D%\*") do (echo --- %%~nxF & type "%%F")
timeout /t 15
