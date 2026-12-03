param(
    [string]$Root = ''
)
$ErrorActionPreference = 'Stop'
if ([string]::IsNullOrEmpty($Root)) {
    $Root = Split-Path -Parent $PSScriptRoot
}
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem

$V = '0.1.0'
$readme = @"
Yomi-Game Mod Launcher $V - Ban portable / Portable edition (Publisher: Yomi-Project)
- Giai nen ra mot thu muc bat ky roi chay YomiGameModLauncher.exe (khong can cai dat).
- Du lieu (mod, preset, nhat ky) luu trong thu muc Data ben canh file exe (vi co file portable.txt).
- Chung chi ky ma tuy chon: Yomi-Project.cer (neu muon Windows tin cay chu ky CN=Yomi-Project).
- Extract anywhere and run YomiGameModLauncher.exe. Data is stored next to the exe (portable.txt).
- Windows 7 SP1+ (x86/x64), Windows 10/11 ARM64. https://github.com/YomiHub-Project/Yomi-Game-Mode
"@ -replace "`r?`n", "`r`n"

foreach ($arch in @('x86', 'x64', 'arm64')) {
    $zipPath = Join-Path $Root "Output\YomiGameModLauncher-$V-Portable-$arch.zip"
    if (Test-Path $zipPath) { Remove-Item -Force $zipPath }
    $z = [System.IO.Compression.ZipFile]::Open($zipPath, [System.IO.Compression.ZipArchiveMode]::Create)
    try {
        $dir = "YomiGameModLauncher-$V-$arch/"
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, (Join-Path $Root "build\YomiGameModLauncher-$arch.exe"), $dir + 'YomiGameModLauncher.exe', [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, (Join-Path $Root 'build\YomiLoader64.exe'), $dir + 'YomiLoader64.exe', [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, (Join-Path $Root 'LICENSE'), $dir + 'LICENSE', [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, (Join-Path $Root 'docs\EXTENSION_GUIDE.html'), $dir + 'docs/EXTENSION_GUIDE.html', [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, (Join-Path $Root "third_party\7zip\bin\$arch\7zz.exe"), $dir + '7z/7zz.exe', [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, (Join-Path $Root 'third_party\7zip\License.txt'), $dir + '7z/License.txt', [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        $wv = Join-Path $Root "third_party\webview2\$arch\WebView2Loader.dll"   # 0.1.0 in-app mod browser (Win10+)
        if (Test-Path $wv) { [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, $wv, $dir + 'WebView2Loader.dll', [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null }
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, (Join-Path $Root 'tools\ORFix\ORFix.ini'), $dir + 'tools/ORFix/ORFix.ini', [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, (Join-Path $Root 'tools\ORFix\LICENSE'), $dir + 'tools/ORFix/LICENSE', [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, (Join-Path $Root 'tools\ORFix\README.txt'), $dir + 'tools/ORFix/README.txt', [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        foreach ($ff in @('unlockfps.exe','LICENSE','README.txt')) {   # 0.0.7 native GI FPS unlocker (x64 tool; also used by x86/ARM64 launcher builds on x64-capable Windows)
            [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, (Join-Path $Root "build\tools\FpsUnlock\$ff"), $dir + "tools/FpsUnlock/$ff", [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        }
        $e1 = $z.CreateEntry($dir + 'portable.txt', [System.IO.Compression.CompressionLevel]::Optimal)
        $sw1 = New-Object System.IO.StreamWriter($e1.Open(), [System.Text.Encoding]::ASCII)
        $sw1.Write("portable`r`n")
        $sw1.Close()
        $e2 = $z.CreateEntry($dir + 'README_PORTABLE.txt', [System.IO.Compression.CompressionLevel]::Optimal)
        $sw2 = New-Object System.IO.StreamWriter($e2.Open(), [System.Text.Encoding]::ASCII)
        $sw2.Write($readme)
        $sw2.Close()
    } finally {
        $z.Dispose()
    }
    Write-Output ("[portable] $zipPath (" + (Get-Item $zipPath).Length + " bytes)")
}
