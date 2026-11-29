@echo off
rem Chep nhat ky moi nhat cua ban cai/bulid (LOCALAPPDATA) ve build\selftest_full.log
for /f "delims=" %%F in ('dir /b /o-d "%LOCALAPPDATA%\YomiGameModLauncher\Logs\yomi-*.log"') do (copy /y "%LOCALAPPDATA%\YomiGameModLauncher\Logs\%%F" "%~dp0..\build\selftest_full.log" >nul & goto done)
:done
