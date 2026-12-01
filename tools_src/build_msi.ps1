param(
    [string]$Version = '0.0.9',
    [string]$Root = '',
    [string]$WixBin = ''
)
$ErrorActionPreference = 'Stop'
if (-not $Root) { $Root = Split-Path -Parent $PSScriptRoot }
$Root = (Resolve-Path -LiteralPath $Root).Path
if ($Version -notmatch '^\d+\.\d+\.\d+$') { throw 'Version must be major.minor.patch.' }
if (-not $WixBin) {
    $candle = Get-Command candle.exe -ErrorAction SilentlyContinue
    if (-not $candle) { throw 'WiX Toolset 3.14 is required; supply -WixBin or add it to PATH.' }
    $WixBin = Split-Path -Parent $candle.Source
}
foreach ($tool in @('heat.exe', 'candle.exe', 'light.exe')) {
    if (-not (Test-Path -LiteralPath (Join-Path $WixBin $tool) -PathType Leaf)) { throw "Missing WiX tool: $tool" }
}
$signScript = Join-Path $Root 'tools_src\sign_file.ps1'
if (-not (Test-Path -LiteralPath $signScript -PathType Leaf)) { throw "Missing signing script: $signScript" }
foreach ($arch in @('x86', 'x64', 'arm64')) {
    $source = Join-Path $Root "Output\portable-$arch"
    $exe = Join-Path $source 'YomiGameModLauncher.exe'
    if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing portable input: $exe" }
    $actualVersion = [Diagnostics.FileVersionInfo]::GetVersionInfo($exe).ProductVersion
    if (-not $actualVersion -or $actualVersion -notmatch ('^' + [regex]::Escape($Version) + '(\.0)?$')) {
        throw "Portable $arch version '$actualVersion' does not match $Version"
    }
    foreach ($required in @('YomiLoader64.exe', 'LICENSE', '7z\7zz.exe', '7z\License.txt',
                            'docs\EXTENSION_GUIDE.html', 'tools\ORFix\ORFix.ini',
                            'tools\ORFix\LICENSE', 'tools\ORFix\README.txt',
                            'tools\FpsUnlock\unlockfps.exe', 'tools\FpsUnlock\LICENSE', 'tools\FpsUnlock\README.txt')) {
        if (-not (Test-Path -LiteralPath (Join-Path $source $required) -PathType Leaf)) {
            throw "Missing $arch payload file: $required"
        }
    }
}
$scratch = Join-Path $Root ("build\msi-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $scratch | Out-Null
try {
    foreach ($arch in @('x86', 'x64', 'arm64')) {
        $source = Join-Path $Root "Output\portable-$arch"
        $stage = Join-Path $scratch $arch
        New-Item -ItemType Directory -Path $stage | Out-Null
        $prefix = (Resolve-Path -LiteralPath $source).Path.TrimEnd('\') + '\'
        $items = Get-ChildItem -LiteralPath $source -Recurse -Force
        foreach ($item in $items) {
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Reparse point in portable input: $($item.FullName)" }
            if ($item.PSIsContainer) { continue }
            $rel = $item.FullName.Substring($prefix.Length)
            if ($rel -match '^(?i:Data)(\\|$)' -or $rel -match '^(?i:portable\.txt|README_PORTABLE\.txt)$') { continue }
            $dst = Join-Path $stage $rel
            $parent = Split-Path -Parent $dst
            if (-not (Test-Path -LiteralPath $parent)) { New-Item -ItemType Directory -Path $parent -Force | Out-Null }
            Copy-Item -LiteralPath $item.FullName -Destination $dst
        }
        Set-Content -LiteralPath (Join-Path $stage 'install_source.msi') -Value 'msi' -Encoding ASCII -NoNewline
        $harvest = Join-Path $scratch "$arch.wxs"
        $groupObj = Join-Path $scratch "$arch-files.wixobj"
        $productObj = Join-Path $scratch "$arch-product.wixobj"
        $msi = Join-Path $scratch "YomiGameModLauncher-$Version-$arch.msi"
        $win64 = if ($arch -eq 'x86') { 'no' } else { 'yes' }
        $programFiles = if ($arch -eq 'x86') { 'ProgramFilesFolder' } else { 'ProgramFiles64Folder' }
        $shortcutGuid = switch ($arch) {
            'x86' { '4C3B9445-1C85-4DFB-B64A-E95302B05301' }
            'x64' { '4C3B9445-1C85-4DFB-B64A-E95302B05302' }
            'arm64' { '4C3B9445-1C85-4DFB-B64A-E95302B05303' }
        }
        $stagedExe = Join-Path $stage 'YomiGameModLauncher.exe'
        $savedExe = Join-Path $scratch "$arch-launcher.exe"
        Move-Item -LiteralPath $stagedExe -Destination $savedExe
        & (Join-Path $WixBin 'heat.exe') dir $stage -nologo -ag -scom -sreg -srd -cg ProductFiles -dr INSTALLFOLDER -var 'var.SourceDir' -out $harvest
        if ($LASTEXITCODE -ne 0) { throw "WiX heat failed for $arch ($LASTEXITCODE)" }
        Move-Item -LiteralPath $savedExe -Destination $stagedExe
        & (Join-Path $WixBin 'candle.exe') -nologo -arch $arch "-dSourceDir=$stage" -out $groupObj $harvest
        if ($LASTEXITCODE -ne 0) { throw "WiX candle failed for $arch files ($LASTEXITCODE)" }
        & (Join-Path $WixBin 'candle.exe') -nologo -arch $arch "-dVersion=$Version" "-dPlatform=$arch" "-dWin64=$win64" "-dProgramFilesDir=$programFiles" "-dShortcutGuid=$shortcutGuid" "-dSourceDir=$stage" -out $productObj (Join-Path $Root 'installer\wix\Product.wxs')
        if ($LASTEXITCODE -ne 0) { throw "WiX candle failed for $arch product ($LASTEXITCODE)" }
        & (Join-Path $WixBin 'light.exe') -nologo -out $msi $productObj $groupObj
        if ($LASTEXITCODE -ne 0) { throw "WiX light failed for $arch ($LASTEXITCODE)" }
        & $signScript -File $msi -Root $Root
    }
    foreach ($arch in @('x86', 'x64', 'arm64')) {
        $name = "YomiGameModLauncher-$Version-$arch.msi"
        Copy-Item -LiteralPath (Join-Path $scratch $name) -Destination (Join-Path $Root "Output\$name") -Force
    }
} finally {
    if (Test-Path -LiteralPath $scratch) { Remove-Item -LiteralPath $scratch -Recurse -Force }
}
