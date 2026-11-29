@echo off
rem Thu thap bang chung: tien trinh dang chay, goi MSIX, chu ky Authenticode (Yomi-Project), log ban MSIX + ban cai dat
set OUT=%~dp0verify_installed.txt
echo === %date% %time% > "%OUT%"
powershell -NoProfile -Command "Get-Process YomiGameModLauncher -ErrorAction SilentlyContinue | Format-List Id,Path,MainWindowTitle,StartTime; Get-AppxPackage YomiHub.YomiGameModLauncher | Format-List Name,Publisher,PublisherId,Version,Architecture,SignatureKind,Status,InstallLocation" >> "%OUT%" 2>&1
echo --- Authenticode --- >> "%OUT%"
powershell -NoProfile -Command "$f=@(Get-ChildItem 'C:\Program Files\Yomi-Game Mod Launcher\*.exe' -ErrorAction SilentlyContinue) + @(Get-Item '%~dp0..\Output\YomiGameModLauncher-0.0.5.1-Setup.exe'); foreach($x in $f){ $s=Get-AuthenticodeSignature $x.FullName; '{0} | Status={1} | Signer={2} | TimeStamper={3}' -f $x.Name,$s.Status,$s.SignerCertificate.Subject,$s.TimeStamperCertificate.Subject }" >> "%OUT%" 2>&1
echo --- MSIX log --- >> "%OUT%"
powershell -NoProfile -Command "Get-ChildItem \"$env:LOCALAPPDATA\Packages\YomiHub.YomiGameModLauncher_*\LocalCache\Local\YomiGameModLauncher\Logs\*.log\" -ErrorAction SilentlyContinue | ForEach-Object { '## ' + $_.FullName; Get-Content $_.FullName -Tail 40 }" >> "%OUT%" 2>&1
echo --- Installed (Setup.exe) log --- >> "%OUT%"
powershell -NoProfile -Command "Get-ChildItem \"$env:LOCALAPPDATA\YomiGameModLauncher\Logs\*.log\" -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1 | ForEach-Object { '## ' + $_.FullName; Get-Content $_.FullName -Tail 40 }" >> "%OUT%" 2>&1
echo --- Start menu --- >> "%OUT%"
dir /b "%ProgramData%\Microsoft\Windows\Start Menu\Programs\Yomi-Game Mod Launcher" >> "%OUT%" 2>&1
reg query "HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" >> "%OUT%" 2>&1
reg query "HKLM\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher" >> "%OUT%" 2>&1
echo --- Tep ban cai 0.0.5.1 (7z, docs) --- >> "%OUT%"
dir /s /b "C:\Program Files\Yomi-Game Mod Launcher\7z" "C:\Program Files\Yomi-Game Mod Launcher\docs" >> "%OUT%" 2>&1
"C:\Program Files\Yomi-Game Mod Launcher\YomiGameModLauncher.exe" --version >> "%OUT%" 2>&1
powershell -NoProfile -Command "$p=(Get-AppxPackage YomiHub.YomiGameModLauncher).InstallLocation; if($p){ Get-ChildItem -Recurse -Name (Join-Path $p 7z),(Join-Path $p docs) }" >> "%OUT%" 2>&1
echo --- Selftest ban cai --- >> "%OUT%"
findstr /C:"SELFTEST RESULT" /C:"SELFTEST FAIL" /C:"PASSED" "%LOCALAPPDATA%\YomiGameModLauncher\Logs\yomi-*.log" >> "%OUT%" 2>&1
echo === DONE >> "%OUT%"
