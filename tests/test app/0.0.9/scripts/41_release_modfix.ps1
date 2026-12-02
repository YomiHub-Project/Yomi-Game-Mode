# 0.0.9: tao GitHub Release external-tools-2026.12.02 cho Yomi-Game-Mod-Fix bang API GitHub voi thong tin dang nhap git/GitHub Desktop da luu tren may (khong in token).
$ErrorActionPreference = 'Stop'
$out  = Join-Path $PSScriptRoot 'rel'
$log  = Join-Path $PSScriptRoot 'release_log_modfix.txt'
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
  $h = @{ Authorization = "token $tok"; Accept = 'application/vnd.github+json'; 'User-Agent' = 'Yomi-Release-ModFix' }
  $api = 'https://api.github.com/repos/YomiHub-Project/Yomi-Game-Mod-Fix'
  $rel = $null
  try { $rel = Invoke-RestMethod -Headers $h -Uri "$api/releases/tags/external-tools-2026.12.02" } catch { }
  if (-not $rel) {
    $body = @{ tag_name = 'external-tools-2026.12.02'; target_commitish = 'main'; name = 'Công cụ gốc / External tools 2026.12.02';
               body = [IO.File]::ReadAllText((Join-Path $out 'RELEASE_NOTES.md'), [Text.Encoding]::UTF8); make_latest = 'true' } | ConvertTo-Json
    $rel = Invoke-RestMethod -Method Post -Headers $h -Uri "$api/releases" -Body ([Text.Encoding]::UTF8.GetBytes($body)) -ContentType 'application/json; charset=utf-8'
    L "created release id=$($rel.id) url=$($rel.html_url)"
  } else { L "release exists id=$($rel.id)" }
  $files = 'GamingFix.exe','genshin_update_mods_41_26.exe','GIFixVersion72.exe','genshin_update_mods_41_13.exe','genshin_update_mods_41_old_versions.zip','GamingFix_source_with_texconv.zip','SHA256SUMS.txt'
  foreach ($f in $files) { if (-not (Test-Path (Join-Path $out $f))) { L "MISSING_LOCAL $f"; throw "missing $f" } }
  $have = @{}; foreach ($a in (Invoke-RestMethod -Headers $h -Uri "$api/releases/$($rel.id)/assets?per_page=100")) { $have[$a.name] = $a }
  foreach ($f in $files) {
    $p = Join-Path $out $f
    if ($have.ContainsKey($f)) {
      if ($have[$f].size -eq (Get-Item $p).Length -and $have[$f].state -eq 'uploaded') { L "skip $f (already uploaded)"; continue }
      Invoke-RestMethod -Method Delete -Headers $h -Uri "$api/releases/assets/$($have[$f].id)" | Out-Null
    }
    L ("uploading $f ({0:N0} bytes) ..." -f (Get-Item $p).Length)
    $u = "https://uploads.github.com/repos/YomiHub-Project/Yomi-Game-Mod-Fix/releases/$($rel.id)/assets?name=$([uri]::EscapeDataString($f))"
    $r = Invoke-RestMethod -Method Post -Headers $h -Uri $u -InFile $p -ContentType 'application/octet-stream' -TimeoutSec 600
    L "uploaded $f $($r.size) $($r.state)"
  }
  L '--- verify'
  $rel2 = Invoke-RestMethod -Headers $h -Uri "$api/releases/$($rel.id)"
  L "tag=$($rel2.tag_name) draft=$($rel2.draft) prerelease=$($rel2.prerelease) url=$($rel2.html_url)"
  
  foreach ($a in $rel2.assets) {
    $loc = (Get-Item (Join-Path $out $a.name)).Length
    $sha = (Get-FileHash (Join-Path $out $a.name) -Algorithm SHA256).Hash.ToLower()
    L ("{0} remote={1} local={2} state={3} digest={4} localsha={5}" -f $a.name, $a.size, $loc, $a.state, $a.digest, $sha)
  }
  if ($rel2.assets.Count -ne $files.Count) { L "ASSET_COUNT_MISMATCH remote=$($rel2.assets.Count) expected=$($files.Count)" } else { L "ASSET_COUNT OK $($files.Count)" }
  L 'RESULT OK'
} catch { L ("ERROR: " + $_.Exception.Message) }
L '=== DONE'
