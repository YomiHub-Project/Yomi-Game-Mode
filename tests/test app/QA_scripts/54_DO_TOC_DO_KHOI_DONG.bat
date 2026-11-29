@echo off
rem QA 0.0.7: do thoi gian khoi dong (den khi co cua so chinh) 0.0.6 vs 0.0.7, 3 lan moi ban -> Output\QA\startup_007.txt
set O=%~dp0..\Output
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp054_do_toc_do.ps1" -O "%O%" > "%O%\QA\startup_007.txt" 2>&1
