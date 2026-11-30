@echo off
rem QA 0.0.8: do thoi gian khoi dong (den khi co cua so chinh) 0.0.6 vs 0.0.8, 3 lan moi ban -> Output\QA\startup_008.txt
set O=%~dp0..\Output
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp054_do_toc_do.ps1" -O "%O%" > "%O%\QA\startup_008.txt" 2>&1
