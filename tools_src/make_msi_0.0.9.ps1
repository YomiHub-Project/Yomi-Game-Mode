param([string]$Root = '', [string]$Version = '0.0.9')
# 0.0.9 (Claude): MSI step, callable from build_win_impl.ps1 or alone (tools_src\BUILD_MSI_0.0.9.bat).
# Payload = the signed Portable zips in Output\ (top folder YomiGameModLauncher-<ver>-<arch>\) -> Output\portable-<arch>\ (temporary)
# -> tools_src\build_msi.ps1 (GitHub Copilot, WiX 3.14) -> Output\YomiGameModLauncher-<ver>-<arch>.msi (signed).
$ErrorActionPreference = 'Stop'
if (-not $Root) { $Root = Split-Path -Parent $PSScriptRoot }
$msiScript = Join-Path $Root 'tools_src\build_msi.ps1'
if (-not (Test-Path $msiScript)) { Write-Output '[msi] tools_src\build_msi.ps1 not found - MSI skipped'; return }

# WiX 3.14: tools\wix (copied once), Program Files, PATH, or the GitHub Copilot session folder where it was first downloaded.
$wixBin = ''
$cands = @((Join-Path $Root 'tools\wix'), 'C:\Program Files (x86)\WiX Toolset v3.14\bin', 'C:\Program Files (x86)\WiX Toolset v3.11\bin')
$cands += @(Get-ChildItem -Path (Join-Path $env:USERPROFILE '.copilot\session-state') -Directory -ErrorAction SilentlyContinue |
            ForEach-Object { Join-Path $_.FullName 'files\wix314' })
foreach ($w in $cands) { if ($w -and (Test-Path (Join-Path $w 'candle.exe'))) { $wixBin = $w; break } }
if (-not $wixBin) { $c = Get-Command candle.exe -ErrorAction SilentlyContinue; if ($c) { $wixBin = Split-Path -Parent $c.Source } }
if (-not $wixBin) { Write-Output '[msi] WiX Toolset 3.14 not found - MSI skipped'; return }
$local = Join-Path $Root 'tools\wix'
if ($wixBin -ne $local -and -not (Test-Path (Join-Path $local 'candle.exe'))) {
    New-Item -ItemType Directory -Force -Path $local | Out-Null
    Copy-Item -Recurse -Force (Join-Path $wixBin '*') $local
    Write-Output "[msi] WiX copied to $local"
    $wixBin = $local
}
Write-Output "[msi] WiX: $wixBin"

foreach ($a in @('x64','x86','arm64')) {
    $pd = Join-Path $Root "Output\portable-$a"; $tmpU = Join-Path $Root "build\msi_unzip_$a"
    foreach ($d in @($pd, $tmpU)) { if (Test-Path $d) { Remove-Item -Recurse -Force $d } }
    Expand-Archive -Force -LiteralPath (Join-Path $Root "Output\YomiGameModLauncher-$Version-Portable-$a.zip") -DestinationPath $tmpU
    $inner = Get-ChildItem -LiteralPath $tmpU -Directory | Select-Object -First 1
    Move-Item -LiteralPath $inner.FullName -Destination $pd
    Remove-Item -Recurse -Force $tmpU
}
try {
    & powershell -NoProfile -ExecutionPolicy Bypass -File $msiScript -Version $Version -Root $Root -WixBin $wixBin 2>&1 | ForEach-Object { "$_" }
} finally {
    foreach ($a in @('x64','x86','arm64')) { $pd = Join-Path $Root "Output\portable-$a"; if (Test-Path $pd) { Remove-Item -Recurse -Force $pd } }
}
foreach ($a in @('x64','x86','arm64')) {
    $m = Join-Path $Root "Output\YomiGameModLauncher-$Version-$a.msi"
    if (Test-Path $m) {
        $sig = Get-AuthenticodeSignature $m
        Write-Output ("[msi] OK {0} {1} bytes signature={2} sha256={3}" -f $a, (Get-Item $m).Length, $sig.Status, (Get-FileHash $m -Algorithm SHA256).Hash.ToLower())
    } else { Write-Output "[msi] MISSING $a" }
}
