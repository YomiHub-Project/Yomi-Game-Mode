@echo off
rem QA 0.0.7: tao ReShade gia trong thu muc game gia GI (dxgi.dll chua chuoi "ReShade", ReShade.ini, 2 preset) - chi de thu giao dien
set D=%~dp0..\Output\QA\fakegame\GI
if not exist "%D%" mkdir "%D%"
powershell -NoProfile -Command "[IO.File]::WriteAllBytes('%D%\dxgi.dll', [Text.Encoding]::ASCII.GetBytes('MZ fake dll for Yomi QA - ReShade marker'))"
(echo [GENERAL]& echo PresetPath=.\ReShadePreset.ini) > "%D%\ReShade.ini"
(echo Techniques=SMAA@SMAA.fx) > "%D%\ReShadePreset.ini"
if not exist "%~dp0..\Output\QA\testmods_007" mkdir "%~dp0..\Output\QA\testmods_007"
(echo Techniques=Clarity@Clarity.fx,Vibrance@Vibrance.fx) > "%~dp0..\Output\QA\testmods_007\Preset Dep Yomi.ini"
dir /b "%D%"
