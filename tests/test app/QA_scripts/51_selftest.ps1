param([string]$O, [string]$Ext)
foreach ($a in @('x64','x86')) {
  $dir = Join-Path $O "QA\st008-$a"
  if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
  Expand-Archive -Force -LiteralPath (Join-Path $O "YomiGameModLauncher-0.0.8-Portable-$a.zip") -DestinationPath $dir
  $exe = Get-ChildItem -Path $dir -Recurse -Filter YomiGameModLauncher.exe | Select-Object -First 1
  $p = Start-Process -FilePath $exe.FullName -ArgumentList @('--selftest','--exit','--ext-dir',"`"$Ext`"") -WorkingDirectory $exe.DirectoryName -Wait -PassThru
  $out = Join-Path $O "QA\selftest_008_$a.txt"
  "exit=$($p.ExitCode)" | Set-Content -Encoding UTF8 $out
  $log = Get-ChildItem (Join-Path $exe.DirectoryName 'Data\Logs\yomi-*.log') | Sort-Object LastWriteTime -Descending | Select-Object -First 1
  if ($log) { Get-Content $log.FullName -Encoding UTF8 | Select-String 'SELFTEST|INFO v7|v8' | ForEach-Object { $_.Line } | Add-Content -Encoding UTF8 $out }
}
'xong' | Set-Content (Join-Path $O 'QA\selftest_008_done.txt')
