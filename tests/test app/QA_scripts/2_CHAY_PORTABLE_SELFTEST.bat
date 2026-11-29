@echo off
rem Chay ban portable x64 o che do tu kiem tra (selftest), giu cua so mo de kiem thu thu cong
set P=%~dp0..\Output\QA\portable-x64
if not exist "%P%\portable.txt" echo portable> "%P%\portable.txt"
start "" "%P%\YomiGameModLauncher.exe" --selftest
