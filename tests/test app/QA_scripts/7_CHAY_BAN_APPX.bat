@echo off
rem Chay ban MSIX (.appxbundle) da cai, che do selftest. Tu do PackageFamilyName (doi khi Publisher doi).
taskkill /IM YomiGameModLauncher.exe >nul 2>&1
for /f "usebackq delims=" %%F in (`powershell -NoProfile -Command "(Get-AppxPackage YomiHub.YomiGameModLauncher).PackageFamilyName"`) do set PFN=%%F
echo PackageFamilyName=%PFN%
start "" explorer.exe "shell:AppsFolder\%PFN%!YomiGameModLauncher"
