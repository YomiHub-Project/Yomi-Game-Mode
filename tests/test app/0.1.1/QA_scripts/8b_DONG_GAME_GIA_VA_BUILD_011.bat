@echo off
rem 0.1.1 (Claude): dong app + cac game gia lap (charmap doi ten) roi build lai 0.1.1 (selftest ReShade tu choi khi "game" dang chay)
taskkill /IM YomiGameModLauncher.exe /F >nul 2>&1
for %%G in (GenshinImpact.exe BlueArchive.exe GTA5.exe witcher3.exe) do taskkill /IM %%G /F >nul 2>&1
timeout /t 2 >nul
call "%~dp071_BUILD_ALL_011.bat"
