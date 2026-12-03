param([Parameter(Mandatory=$true)][string]$Root)
# 0.1.0 (Claude): fetch the game-specific code of each extension (extensions.lock: repo + commit + files with SHA-256)
# into build\ext-src\<id>\<path>. Files are cached by SHA-256 in build\ext-src\_store\ - the same bytes are downloaded once
# even when several extensions ship them, and never again while the hash matches (offline rebuilds work from the cache).
$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$lock = Get-Content -Raw -Encoding UTF8 (Join-Path $Root 'extensions.lock') | ConvertFrom-Json
$base = Join-Path $Root 'build\ext-src'
$store = Join-Path $base '_store'
New-Item -ItemType Directory -Force -Path $store | Out-Null
$downloaded = 0; $reused = 0
function Get-Sha([string]$p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToLower() }
foreach ($e in $lock.extensions) {
    foreach ($f in $e.files) {
        if ($f.path -match '\.\.' -or $f.path -match ':' -or $f.sha256 -notmatch '^[0-9a-f]{64}$') { throw "extensions.lock: unsafe entry $($e.id) $($f.path)" }
        $obj = Join-Path $store $f.sha256
        if (-not (Test-Path $obj) -or (Get-Sha $obj) -ne $f.sha256) {
            $url = "https://raw.githubusercontent.com/$($e.repo)/$($e.commit)/$($f.path)"
            Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile "$obj.part"
            if ((Get-Sha "$obj.part") -ne $f.sha256) { Remove-Item "$obj.part" -Force; throw "SHA-256 mismatch: $url" }
            Move-Item -Force "$obj.part" $obj
            $downloaded++
        } else { $reused++ }
        $dst = Join-Path (Join-Path $base $e.id) ($f.path -replace '/', '\')
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dst) | Out-Null
        Copy-Item -Force $obj $dst
    }
}
Write-Output "[ext-src] $downloaded downloaded, $reused reused from build\ext-src\_store (SHA-256 verified)"
