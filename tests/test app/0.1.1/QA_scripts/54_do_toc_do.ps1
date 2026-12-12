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
foreach ($v in @('0.1.0','0.1.1')) {
  if (-not (Get-ChildItem -Path $O -Recurse -Filter "YomiGameModLauncher-$v-Portable-x64.zip" | Select-Object -First 1)) {
    # 0.1.1: the old version was removed from the PC after its release -> fetch it from GitHub Releases for the comparison
    New-Item -ItemType Directory -Force -Path (Join-Path $O 'QA\old') | Out-Null
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    try { Invoke-WebRequest -UseBasicParsing -Uri "https://github.com/YomiHub-Project/Yomi-Game-Mode/releases/download/v$v/YomiGameModLauncher-$v-Portable-x64.zip" -OutFile (Join-Path $O "QA\old\YomiGameModLauncher-$v-Portable-x64.zip") } catch { "Tai $v loi: $_" }
  }
  $dir = Join-Path $O "QA\speed-$v"
  if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
  $zip = Get-ChildItem -Path $O -Recurse -Filter "YomiGameModLauncher-$v-Portable-x64.zip" | Select-Object -First 1
  if (-not $zip) { "Khong thay Portable x64 $v"; continue }
  Expand-Archive -Force -LiteralPath $zip.FullName -DestinationPath $dir
  $exe = Get-ChildItem -Path $dir -Recurse -Filter YomiGameModLauncher.exe | Select-Object -First 1
  Measure-App $exe.FullName "Portable x64 $v"
}
"--- Dung luong goi ---"
Get-ChildItem -Path $O -Recurse -File | Where-Object { $_.Name -match '^YomiGameModLauncher-0\.1\.[01]' } | Sort-Object Name | ForEach-Object { "{0} | {1} bytes" -f $_.Name, $_.Length }
