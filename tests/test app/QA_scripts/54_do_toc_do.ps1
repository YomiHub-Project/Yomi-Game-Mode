param([string]$O)
$ErrorActionPreference = 'Continue'
function Measure-App($exe, $label) {
  $times = @()
  for ($i = 0; $i -lt 3; $i++) {
    Get-Process YomiGameModLauncher -ErrorAction SilentlyContinue | Stop-Process -Force
    Start-Sleep -Milliseconds 800
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $p = Start-Process -FilePath $exe -PassThru
    while ($sw.ElapsedMilliseconds -lt 20000) { $p.Refresh(); if ($p.MainWindowHandle -ne 0) { break }; Start-Sleep -Milliseconds 20 }
    $sw.Stop(); $times += $sw.ElapsedMilliseconds
    Start-Sleep -Milliseconds 1500
    $p.Refresh(); $ws = [math]::Round($p.WorkingSet64 / 1MB, 1)
    Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
  }
  $avg = [math]::Round(($times | Measure-Object -Average).Average)
  "{0}: {1} ms (trung binh {2} ms), RAM sau 1.5 s ~ {3} MB, exe {4} bytes" -f $label, ($times -join ' / '), $avg, $ws, (Get-Item $exe).Length
}
foreach ($v in @('0.0.6','0.0.7')) {
  $dir = Join-Path $O "QA\speed-$v"
  if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
  $zip = Get-ChildItem -Path $O -Recurse -Filter "YomiGameModLauncher-$v-Portable-x64.zip" | Select-Object -First 1
  if (-not $zip) { "Khong thay Portable x64 $v"; continue }
  Expand-Archive -Force -LiteralPath $zip.FullName -DestinationPath $dir
  $exe = Get-ChildItem -Path $dir -Recurse -Filter YomiGameModLauncher.exe | Select-Object -First 1
  Measure-App $exe.FullName "Portable x64 $v"
}
"--- Dung luong goi ---"
Get-ChildItem -Path $O -Recurse -File | Where-Object { $_.Name -match '^YomiGameModLauncher-0\.0\.[67]' } | Sort-Object Name | ForEach-Object { "{0} | {1} bytes" -f $_.Name, $_.Length }
