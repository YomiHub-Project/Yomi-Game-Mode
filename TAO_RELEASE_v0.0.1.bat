@echo off
rem ==== Tao GitHub Release v0.0.1 cho Yomi-Game Mod Launcher (chu du an tu chay) ====
cd /d "%~dp0Output"
where gh >nul 2>&1
if %errorlevel%==0 (
  gh release create v0.0.1 --repo YomiHub-Project/Yomi-Game-Mode --target main --title "Yomi-Game Mod Launcher 0.0.1" --notes-file RELEASE_NOTES_v0.0.1.md "YomiGameModLauncher-0.0.1-Setup.exe" "YomiGameModLauncher-0.0.1.appxbundle" "YomiHub-Project-Test.cer" "YomiGameModLauncher-0.0.1-Portable-x64.zip" "YomiGameModLauncher-0.0.1-Portable-x86.zip" "YomiGameModLauncher-0.0.1-Portable-arm64.zip"
  gh release view v0.0.1 --repo YomiHub-Project/Yomi-Game-Mode
  pause
) else (
  echo Khong co GitHub CLI. Mo trang tao Release va thu muc Output de keo-tha 6 tep.
  start "" "https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/new?tag=v0.0.1&target=main&title=Yomi-Game+Mod+Launcher+0.0.1"
  start "" explorer "%CD%"
  start "" notepad "%CD%\RELEASE_NOTES_v0.0.1.md"
)
