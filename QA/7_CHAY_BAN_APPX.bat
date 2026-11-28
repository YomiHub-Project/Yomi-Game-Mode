@echo off
rem Chay ban MSIX (.appxbundle) da cai, che do selftest
taskkill /IM YomiGameModLauncher.exe >nul 2>&1
start "" explorer.exe "shell:AppsFolder\YomiHub.YomiGameModLauncher_s2nzpqhm4qvqm!YomiGameModLauncher"
