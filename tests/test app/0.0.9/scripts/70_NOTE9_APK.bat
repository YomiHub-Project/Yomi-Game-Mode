@echo off
rem QA 0.0.9: cai APK moi nhat (sua TLS) len Galaxy Note 9 (arm64) va emulator (x86_64), mo app, chup man hinh, lay log
set D=%~dp0
set OUT=%D%note9_log.txt
set ADB=%LOCALAPPDATA%\Microsoft\WinGet\Packages\Genymobile.scrcpy_Microsoft.Winget.Source_8wekyb3d8bbwe\scrcpy-win64-v5.0.1\adb.exe
if exist "%LOCALAPPDATA%\Android\Sdk\platform-tools\adb.exe" set ADB=%LOCALAPPDATA%\Android\Sdk\platform-tools\adb.exe
set PKG=com.yomiproject.gamemodlauncher
set O=D:\A.I Project\GitHub\Yomi-Game-Mode\Output
echo === %date% %time% > "%OUT%"
"%ADB%" devices -l >> "%OUT%" 2>&1
call :one 281038ac31217ece "%O%\YomiGameModLauncher-0.0.9-arm64-v8a.apk" note9
call :one emulator-5554 "%O%\YomiGameModLauncher-0.0.9-x86_64.apk" emu
echo DONE>> "%OUT%"
goto :eof
:one
echo ===== %1 %3 >> "%OUT%"
"%ADB%" -s %1 shell getprop ro.build.version.release >> "%OUT%" 2>&1
"%ADB%" -s %1 shell getprop ro.build.version.sdk >> "%OUT%" 2>&1
"%ADB%" -s %1 install -r %2 >> "%OUT%" 2>&1
"%ADB%" -s %1 shell am force-stop %PKG%
"%ADB%" -s %1 logcat -c
"%ADB%" -s %1 shell monkey -p %PKG% 1 >> "%OUT%" 2>&1
timeout /t 12 >nul
"%ADB%" -s %1 exec-out screencap -p > "%D%%3_01_mo_app.png"
"%ADB%" -s %1 shell dumpsys package %PKG% | findstr /i "versionName versionCode" >> "%OUT%" 2>&1
"%ADB%" -s %1 shell pidof %PKG% >> "%OUT%" 2>&1
echo --- crash/err >> "%OUT%"
"%ADB%" -s %1 logcat -d -b crash >> "%OUT%" 2>&1
"%ADB%" -s %1 logcat -d *:E | findstr /i "yomi gamemod SSL TLS Certificate AndroidRuntime" >> "%OUT%" 2>&1
goto :eof
