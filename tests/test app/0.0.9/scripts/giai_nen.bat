@echo off
set Z=D:\A.I Project\A.I Project - Game Mode\Game Mod Launcher\build\7z\7zz.exe
set T=D:\A.I Project\yh\modfix_x\src
set O=D:\A.I Project\yh\modfix_x
"%Z%" x -y "-o%O%\gamingfix" "%T%\GamingFix.part1.rar" > "%O%\log.txt" 2>&1
"%Z%" x -y "-o%O%\b2e3b" "%T%\genshin_update_mods_41_26_b2e3b.rar" >> "%O%\log.txt" 2>&1
echo DONE>> "%O%\log.txt"
