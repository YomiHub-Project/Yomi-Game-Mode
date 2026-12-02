@echo off
rem QA 0.0.9: build lai 3 APK (sua putIfAbsent API 23) + lint NewApi, log build_apk_log.txt
set D=%~dp0
set LOG=%D%build_apk_log.txt
if exist "D:\Programs\ADS\jbr\bin\java.exe" set JAVA_HOME=D:\Programs\ADS\jbr
echo JAVA_HOME=%JAVA_HOME% > "%D%java_home.txt"
for %%S in ("%LOCALAPPDATA%\Android\Sdk" "D:\Programs\Android\Sdk" "D:\Android\Sdk" "C:\Android\Sdk" "D:\Programs\ADS\Sdk") do if exist "%%~S\platform-tools" if not defined ANDROID_HOME set ANDROID_HOME=%%~S
echo ANDROID_HOME=%ANDROID_HOME% >> "%D%java_home.txt"
cd /d "D:\A.I Project\GitHub\Yomi-Game-Mode\android"
echo === %date% %time% > "%LOG%"
call gradlew.bat --no-daemon :app:assembleRelease >> "%LOG%" 2>&1
echo ASSEMBLE_EXIT=%ERRORLEVEL% >> "%LOG%"
call gradlew.bat --no-daemon :app:lintRelease --continue >> "%LOG%" 2>&1
echo LINT_EXIT=%ERRORLEVEL% >> "%LOG%"
echo DONE>> "%LOG%"
