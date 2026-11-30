@echo off
rem QA 0.0.8: selftest Portable x64 + x86 (thu muc moi, extension tu repo) -> Output\QA\selftest_008_x64.txt / _x86.txt
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp051_selftest.ps1" -O "%~dp0..\Output" -Ext "%~dp0..\extensions"
