@echo off
rem Yomi-Game Mod Launcher 0.1.1 - build + sign .appxbundle with the Windows SDK (makeappx/signtool).
rem Run by double-click. Output: ..\Output\YomiGameModLauncher-0.1.1.appxbundle  Log: build_appx_log.txt
setlocal
cd /d "%~dp0"
set SDK=C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64
if not exist "%SDK%\makeappx.exe" for /d %%d in ("C:\Program Files (x86)\Windows Kits\10\bin\10.*") do if exist "%%d\x64\makeappx.exe" set SDK=%%d\x64
set LOG=%~dp0build_appx_log.txt
echo ==== %date% %time% SDK=%SDK% > "%LOG%"
if not exist out mkdir out
del /q out\*.appx >nul 2>&1
rem 0.1.1: resources.pri so Windows picks Assets\*.scale-NNN / targetsize-NN by display scale (logo sheet)
if not exist priconfig.xml "%SDK%\makepri.exe" createconfig /cf priconfig.xml /dq vi-VN /pv 10.0.0 /o >> "%LOG%" 2>&1
for %%a in (x86 x64 arm64) do (
  echo [makepri %%a] >> "%LOG%"
  "%SDK%\makepri.exe" new /pr "stage\%%a" /cf priconfig.xml /of "stage\%%a\resources.pri" /mn "stage\%%a\AppxManifest.xml" /o >> "%LOG%" 2>&1
  if errorlevel 1 echo [ERROR] makepri %%a failed >> "%LOG%"
  echo [pack %%a] >> "%LOG%"
  "%SDK%\makeappx.exe" pack /o /d "stage\%%a" /p "out\YomiGameModLauncher_0.1.1_%%a.appx" >> "%LOG%" 2>&1
)
echo [bundle] >> "%LOG%"
"%SDK%\makeappx.exe" bundle /o /bv 0.1.1.0 /d out /p "..\Output\YomiGameModLauncher-0.1.1.appxbundle" >> "%LOG%" 2>&1
set /p PASS=<cert\pfx_password_yomi.txt
echo [sign] >> "%LOG%"
"%SDK%\signtool.exe" sign /fd SHA256 /f "cert\Yomi-Project.pfx" /p %PASS% /tr http://timestamp.digicert.com /td SHA256 "..\Output\YomiGameModLauncher-0.1.1.appxbundle" >> "%LOG%" 2>&1
if errorlevel 1 (
  echo [WARN] Timestamp failed for appxbundle, retrying without /tr >> "%LOG%"
  "%SDK%\signtool.exe" sign /fd SHA256 /f "cert\Yomi-Project.pfx" /p %PASS% "..\Output\YomiGameModLauncher-0.1.1.appxbundle" >> "%LOG%" 2>&1
)
echo [verify] >> "%LOG%"
"%SDK%\signtool.exe" verify /pa /v "..\Output\YomiGameModLauncher-0.1.1.appxbundle" >> "%LOG%" 2>&1
copy /y "cert\Yomi-Project.cer" "..\Output\Yomi-Project.cer" >> "%LOG%"
echo ==== DONE >> "%LOG%"
endlocal