@echo off
rem QA 0.1.1: do thoi gian khoi dong 0.1.0 vs 0.1.1 (Portable x64, 3 lan moi ban) -> Output\QA\startup_011.txt
set O=%~dp0..\Output
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp054_do_toc_do.ps1" -O "%O%" > "%O%\QA\startup_011.txt" 2>&1
