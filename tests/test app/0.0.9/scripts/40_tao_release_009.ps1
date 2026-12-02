# 0.0.9: tao GitHub Release v0.0.9 bang API GitHub voi thong tin dang nhap git/GitHub Desktop da luu tren may (khong in token).
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$out  = Join-Path $root 'Output'
$log  = Join-Path $PSScriptRoot 'release_log_009.txt'
function L($m) { Write-Host $m; Add-Content -Path $log -Value $m -Encoding UTF8 }
Set-Content -Path $log -Value ("=== " + (Get-Date -Format s)) -Encoding UTF8
try {
  $git = (Get-Command git.exe -ErrorAction SilentlyContinue).Source
  if (-not $git) {
    $cand = Get-ChildItem "$env:LOCALAPPDATA\GitHubDesktop\app-*\resources\app\git\cmd\git.exe" -ErrorAction SilentlyContinue | Sort-Object FullName -Descending | Select-Object -First 1
    if ($cand) { $git = $cand.FullName }
  }
  if (-not $git) { L 'NO_GIT'; throw 'git.exe not found' }
  L "git=$git"
  $env:GIT_TERMINAL_PROMPT = '0'
  $cred = "protocol=https`nhost=github.com`n`n" | & $git credential fill 2>$null
  $tok = ($cred | Where-Object { $_ -like 'password=*' } | Select-Object -First 1) -replace '^password=', ''
  $usr = ($cred | Where-Object { $_ -like 'username=*' } | Select-Object -First 1) -replace '^username=', ''
  if (-not $tok) { L 'NO_CREDENTIAL'; throw 'no stored GitHub credential' }
  L "credential user=$usr (token length $($tok.Length))"
  [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
  [Net.ServicePointManager]::Expect100Continue = $false
  $h = @{ Authorization = "token $tok"; Accept = 'application/vnd.github+json'; 'User-Agent' = 'Yomi-Release-0.0.9' }
  $api = 'https://api.github.com/repos/YomiHub-Project/Yomi-Game-Mode'
  $rel = $null
  try { $rel = Invoke-RestMethod -Headers $h -Uri "$api/releases/tags/v0.0.9" } catch { }
  if (-not $rel) {
    $body = @{ tag_name = 'v0.0.9'; target_commitish = 'main'; name = 'Yomi-Game Mod Launcher v0.0.9';
               body = [IO.File]::ReadAllText((Join-Path $out 'RELEASE_NOTES_v0.0.9.md'), [Text.Encoding]::UTF8); make_latest = 'true' } | ConvertTo-Json
    $rel = Invoke-RestMethod -Method Post -Headers $h -Uri "$api/releases" -Body ([Text.Encoding]::UTF8.GetBytes($body)) -ContentType 'application/json; charset=utf-8'
    L "created release id=$($rel.id) url=$($rel.html_url)"
  } else { L "release exists id=$($rel.id)" }
  $files = 'YomiGameModLauncher-0.0.9-arm64-v8a.apk','YomiGameModLauncher-0.0.9-armeabi-v7a.apk','YomiGameModLauncher-0.0.9-x86_64.apk',
           'YomiGameModLauncher-0.0.9-Setup.exe','YomiGameModLauncher-0.0.9-x64.msi','YomiGameModLauncher-0.0.9-x86.msi','YomiGameModLauncher-0.0.9-arm64.msi',
           'YomiGameModLauncher-0.0.9-Portable-x64.zip','YomiGameModLauncher-0.0.9-Portable-x86.zip','YomiGameModLauncher-0.0.9-Portable-arm64.zip',
           'YomiGameModLauncher-0.0.9.appxbundle','YomiGameModLauncher-0.0.9-x86_64.AppImage','YomiGameModLauncher-0.0.9-Linux-x86_64.tar.gz','Yomi-Project.cer','SHA256SUMS_v0.0.9.txt'
  foreach ($f in $files) { if (-not (Test-Path (Join-Path $out $f))) { L "MISSING_LOCAL $f"; throw "missing $f" } }
  $have = @{}; foreach ($a in (Invoke-RestMethod -Headers $h -Uri "$api/releases/$($rel.id)/assets?per_page=100")) { $have[$a.name] = $a }
  foreach ($f in $files) {
    $p = Join-Path $out $f
    if ($have.ContainsKey($f)) {
      if ($have[$f].size -eq (Get-Item $p).Length -and $have[$f].state -eq 'uploaded') { L "skip $f (already uploaded)"; continue }
      Invoke-RestMethod -Method Delete -Headers $h -Uri "$api/releases/assets/$($have[$f].id)" | Out-Null
    }
    L ("uploading $f ({0:N0} bytes) ..." -f (Get-Item $p).Length)
    $u = "https://uploads.github.com/repos/YomiHub-Project/Yomi-Game-Mode/releases/$($rel.id)/assets?name=$([uri]::EscapeDataString($f))"
    $ok = $false
    for ($try = 1; $try -le 4 -and -not $ok; $try++) {
      try {
        $r = Invoke-RestMethod -Method Post -Headers $h -Uri $u -InFile $p -ContentType 'application/octet-stream' -TimeoutSec 1200
        L "uploaded $f $($r.size) $($r.state)"; $ok = $true
      } catch {
        L "retry $try $f : $($_.Exception.Message)"
        Start-Sleep -Seconds (10 * $try)
        foreach ($a in (Invoke-RestMethod -Headers $h -Uri "$api/releases/$($rel.id)/assets?per_page=100")) { if ($a.name -eq $f) { Invoke-RestMethod -Method Delete -Headers $h -Uri "$api/releases/assets/$($a.id)" | Out-Null } }
      }
    }
    if (-not $ok) { throw "upload failed $f" }
  }
  L '--- verify'
  $rel2 = Invoke-RestMethod -Headers $h -Uri "$api/releases/$($rel.id)"
  L "tag=$($rel2.tag_name) draft=$($rel2.draft) prerelease=$($rel2.prerelease) url=$($rel2.html_url)"
  $latest = Invoke-RestMethod -Headers $h -Uri "$api/releases/latest"; L "latest=$($latest.tag_name)"
  foreach ($a in $rel2.assets) {
    $loc = (Get-Item (Join-Path $out $a.name)).Length
    $sha = (Get-FileHash (Join-Path $out $a.name) -Algorithm SHA256).Hash.ToLower()
    L ("{0} remote={1} local={2} state={3} digest={4} localsha={5}" -f $a.name, $a.size, $loc, $a.state, $a.digest, $sha)
  }
  if ($rel2.assets.Count -ne $files.Count) { L "ASSET_COUNT_MISMATCH remote=$($rel2.assets.Count) expected=$($files.Count)" } else { L "ASSET_COUNT OK $($files.Count)" }
  L 'RESULT OK'
} catch { L ("ERROR: " + $_.Exception.Message) }
L '=== DONE'
