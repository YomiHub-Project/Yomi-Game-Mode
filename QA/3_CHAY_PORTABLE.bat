@echo off
rem Chay ban portable x64 binh thuong
set P=%~dp0..\Output\QA\portable-x64
if not exist "%P%\portable.txt" echo portable> "%P%\portable.txt"
start "" "%P%\YomiGameModLauncher.exe"
