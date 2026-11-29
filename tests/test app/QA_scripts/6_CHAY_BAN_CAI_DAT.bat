@echo off
rem Chay ban DA CAI DAT (Setup.exe) o che do selftest, giu cua so
taskkill /IM YomiGameModLauncher.exe >nul 2>&1
start "" "C:\Program Files\Yomi-Game Mod Launcher\YomiGameModLauncher.exe" --selftest --ext-dir "%~dp0..\extensions"
