@echo off
rem QA 0.0.5: xem noi dung tep game GTA V gia lap (sau khi bat/tat mod, Skin Menu, FOMOD)
set D=%~dp0..\Output\QA\fakegame\GTAV
for /r "%D%" %%F in (*.ytd *.txt *.rpf) do (echo --- %%F & type "%%F")
timeout /t 15
