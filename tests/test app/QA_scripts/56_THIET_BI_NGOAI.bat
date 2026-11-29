@echo off
rem QA 0.0.7: kiem tra thiet bi ngoai (adb, o dia, thiet bi di dong MTP) -> Output\QA\devices_007.txt
set F=%~dp0..\Output\QA\devices_007.txt
echo === %date% %time% > "%F%"
where adb >> "%F%" 2>&1 && adb devices -l >> "%F%" 2>&1
powershell -NoProfile -Command "Get-CimInstance Win32_LogicalDisk | Format-Table DeviceID,DriveType,VolumeName,Size -AutoSize; Get-PnpDevice -PresentOnly | Where-Object { $_.Class -in 'WPD','USB','AndroidUsbDeviceClass','Image' } | Format-Table Class,FriendlyName,Status -AutoSize" >> "%F%" 2>&1
