param(
    [Parameter(Mandatory=$true)][string]$Root,
    [string]$Mode = 'all',
    [string]$VsBuild = '',
    [string]$Objdump = ''
)
$ErrorActionPreference = 'Stop'
$V = '0.1.0'   # 0.1.0: version in one place

Write-Output ('==== Yomi-Game Mod Launcher ' + $V + ' Windows Build ====')
Write-Output ("Date: " + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'))
Write-Output ("Mode: " + $Mode)
Write-Output ("Toolchain: MSVC Build Tools ($VsBuild) with static CRT (/MT)")
Write-Output 'Note: Machine has D:\yhmingw64 (UCRT x64-only, no x86/ARM64); MSVC /MT produces x86/x64 without ucrtbase/api-ms-win DLL imports plus native ARM64.'
Write-Output ''

function Invoke-BuildTarget([string]$arch, [string]$vcvarsName, [string]$subVer) {
    $obj = Join-Path $Root "build\obj-$arch"
    New-Item -ItemType Directory -Force -Path $obj | Out-Null
    Get-ChildItem $obj -Include *.obj, *.res -ErrorAction SilentlyContinue | Remove-Item -Force
    $vcvars = Join-Path $VsBuild $vcvarsName
    if (-not (Test-Path $vcvars)) { throw "Missing $vcvars" }
    Write-Output "== [$arch] Initializing $vcvars =="

    $lzmaList = @('7zAlloc','7zArcIn','7zBuf','7zCrc','7zCrcOpt','7zDec','7zStream','Bcj2','Bra','Bra86','BraIA64','CpuArch','Delta','Lzma2Dec','LzmaDec','Ppmd7','Ppmd7Dec')
    $cppList = @('main','ui','games','config','util','log','net','i18n','mods','packages','ui_game','ui_settings','extensions','archive','platforms','fps','search','ui_search','pakmods','modmenu','assetmods','fomod','gbtools','hmm','dlbar','hashdb','reshade','selftest_v7','importers','credits','catalogs','extstore','webview')
    $lzmaCmds = ($lzmaList | ForEach-Object { "cl %CFLAGS_LZMA% /Fo`"$obj\lz_$_.obj`" `"$Root\third_party\lzma\$_.c`" || exit /b 1" }) -join "`r`n"
    $cppFiles = ($cppList | ForEach-Object { "`"$Root\src\$_.cpp`"" }) -join ' '
    # 0.1.0: game-specific code from the extension repos (tools_src\fetch_ext_src.ps1 -> build\ext-src\<id>\src\windows)
    $extDirs = @(Get-ChildItem (Join-Path $Root 'build\ext-src') -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -ne '_store' } |
                 ForEach-Object { Join-Path $_.FullName 'src\windows' } | Where-Object { Test-Path $_ })
    $extCpp = @($extDirs | ForEach-Object { Get-ChildItem $_ -Filter *.cpp } | ForEach-Object { "`"$($_.FullName)`"" }) -join ' '
    $extInc = @($extDirs | ForEach-Object { "/I`"$_`"" }) -join ' '

    $tmpBat = Join-Path $env:TEMP "yomi_build_$arch.bat"
    $script = @"
@echo off
call "$vcvars" || exit /b 1
set CFLAGS_MINIZ=/nologo /c /TC /O1 /Os /Gy /GF /GL /MT /DNDEBUG /DMINIZ_NO_STDIO /DMINIZ_NO_TIME /DMINIZ_NO_ZLIB_COMPATIBLE_NAMES
set CFLAGS_LZMA=/nologo /c /TC /O1 /Os /Gy /GF /GL /MT /DNDEBUG /D_7ZIP_ST /D_WIN32_WINNT=0x0601
set CXXFLAGS=/nologo /c /std:c++17 /utf-8 /W3 /O1 /Os /Gy /GF /GL /MT /EHsc /DNDEBUG /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /DNOMINMAX /I"$Root\src" /I"$Root\third_party\miniz" /I"$Root\third_party\lzma" /I"$Root\third_party\qrcodegen" /I"$Root\third_party\webview2\include" $extInc
cl %CFLAGS_MINIZ% /Fo"$obj\miniz.obj" "$Root\third_party\miniz\miniz_all.c" || exit /b 1
$lzmaCmds
cl %CXXFLAGS% /Fo"$obj\\" $cppFiles $extCpp || exit /b 1
cl %CXXFLAGS% /Fo"$obj\qrcodegen.obj" "$Root\third_party\qrcodegen\qrcodegen.cpp" || exit /b 1
pushd "$Root\res"
rc /nologo /fo "$obj\app.res" app.rc || (popd & exit /b 1)
popd
link /nologo /LTCG /OPT:REF /OPT:ICF /MANIFEST:NO /SUBSYSTEM:WINDOWS$subVer /OUT:"$Root\build\YomiGameModLauncher-$arch.exe" "$obj\*.obj" "$obj\app.res" crypt32.lib comctl32.lib gdiplus.lib winhttp.lib uxtheme.lib dwmapi.lib shlwapi.lib ole32.lib oleaut32.lib comdlg32.lib shell32.lib gdi32.lib user32.lib advapi32.lib kernel32.lib ws2_32.lib iphlpapi.lib || exit /b 1
"@ -replace "`r?`n", "`r`n"
    [System.IO.File]::WriteAllText($tmpBat, $script, [System.Text.Encoding]::ASCII)
    try {
        & cmd.exe /c "`"$tmpBat`"" 2>&1 | ForEach-Object { "$_" }
        if ($LASTEXITCODE -ne 0) { throw "Build failed for $arch (exit $LASTEXITCODE)" }
    } finally {
        Remove-Item $tmpBat -Force -ErrorAction SilentlyContinue
    }
    $exe = Get-Item (Join-Path $Root "build\YomiGameModLauncher-$arch.exe")
    Write-Output "[$arch] Built $($exe.Name) ($($exe.Length) bytes)"
}

function Invoke-BuildLoader() {
    $obj = Join-Path $Root 'build\obj-loader'
    New-Item -ItemType Directory -Force -Path $obj | Out-Null
    Get-ChildItem $obj -Include *.obj, *.res -ErrorAction SilentlyContinue | Remove-Item -Force
    $vcvars = Join-Path $VsBuild 'vcvars64.bat'
    Write-Output "== [loader x64] Initializing $vcvars =="
    $tmpBat = Join-Path $env:TEMP 'yomi_build_loader.bat'
    $script = @"
@echo off
call "$vcvars" || exit /b 1
cl /nologo /c /std:c++17 /utf-8 /W3 /O1 /Os /Gy /GF /GL /MT /DNDEBUG /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /DNOMINMAX /Fo"$obj\yomiloader.obj" "$Root\loader\yomiloader.cpp" || exit /b 1
pushd "$Root\res"
rc /nologo /fo "$obj\loader.res" loader.rc || (popd & exit /b 1)
popd
link /nologo /LTCG /OPT:REF /OPT:ICF /MANIFEST:NO /SUBSYSTEM:WINDOWS,6.01 /OUT:"$Root\build\YomiLoader64.exe" "$obj\yomiloader.obj" "$obj\loader.res" shell32.lib user32.lib advapi32.lib kernel32.lib || exit /b 1
"@ -replace "`r?`n", "`r`n"
    [System.IO.File]::WriteAllText($tmpBat, $script, [System.Text.Encoding]::ASCII)
    try {
        & cmd.exe /c "`"$tmpBat`"" 2>&1 | ForEach-Object { "$_" }
        if ($LASTEXITCODE -ne 0) { throw "Loader build failed (exit $LASTEXITCODE)" }
    } finally {
        Remove-Item $tmpBat -Force -ErrorAction SilentlyContinue
    }
    $exe = Get-Item (Join-Path $Root 'build\YomiLoader64.exe')
    Write-Output "[loader] Built $($exe.Name) ($($exe.Length) bytes)"
}

function Invoke-BuildFpsUnlock() {
    # 0.0.7: xiaonian233/genshin-fps-unlock (MIT) -> build\tools\FpsUnlock\unlockfps.exe (x64 only: Genshin Impact is x64)
    $obj = Join-Path $Root 'build\obj-fpsunlock'
    New-Item -ItemType Directory -Force -Path $obj | Out-Null
    Get-ChildItem $obj -Include *.obj -ErrorAction SilentlyContinue | Remove-Item -Force
    $out = Join-Path $Root 'build\tools\FpsUnlock'
    New-Item -ItemType Directory -Force -Path $out | Out-Null
    $vcvars = Join-Path $VsBuild 'vcvars64.bat'
    Write-Output "== [unlockfps x64] Initializing $vcvars =="
    $src = Join-Path $Root 'third_party\genshin-fps-unlock'
    $tmpBat = Join-Path $env:TEMP 'yomi_build_unlockfps.bat'
    $script = @"
@echo off
call "$vcvars" || exit /b 1
cl /nologo /c /std:c++17 /source-charset:utf-8 /execution-charset:.936 /W3 /O1 /Os /Gy /GF /GL /MT /EHsc /DNDEBUG /D_CRT_SECURE_NO_WARNINGS /Fo"$obj\main.obj" "$src\main.cpp" || exit /b 1
link /nologo /LTCG /OPT:REF /OPT:ICF /SUBSYSTEM:CONSOLE,6.01 /MANIFEST:EMBED /MANIFESTINPUT:"$src\unlockfps.manifest" /MANIFESTUAC:NO /OUT:"$out\unlockfps.exe" "$obj\main.obj" psapi.lib user32.lib advapi32.lib kernel32.lib || exit /b 1
"@ -replace "`r?`n", "`r`n"
    [System.IO.File]::WriteAllText($tmpBat, $script, [System.Text.Encoding]::ASCII)
    try {
        & cmd.exe /c "`"$tmpBat`"" 2>&1 | ForEach-Object { "$_" }
        if ($LASTEXITCODE -ne 0) { throw "unlockfps build failed (exit $LASTEXITCODE)" }
    } finally {
        Remove-Item $tmpBat -Force -ErrorAction SilentlyContinue
    }
    Copy-Item -Force (Join-Path $Root 'tools\FpsUnlock\LICENSE') (Join-Path $out 'LICENSE')
    Copy-Item -Force (Join-Path $Root 'tools\FpsUnlock\README.txt') (Join-Path $out 'README.txt')
    $exe = Get-Item (Join-Path $out 'unlockfps.exe')
    Write-Output "[unlockfps] Built $($exe.FullName) ($($exe.Length) bytes)"
}

if ($Mode -ne 'package') {
    & (Join-Path $Root 'tools_src\fetch_ext_src.ps1') -Root $Root
    Invoke-BuildTarget 'x86' 'vcvarsamd64_x86.bat' ',6.01'
    Invoke-BuildTarget 'x64' 'vcvars64.bat' ',6.01'
    Invoke-BuildTarget 'arm64' 'vcvarsamd64_arm64.bat' ''
    Invoke-BuildLoader
    Invoke-BuildFpsUnlock

    Write-Output ''
    Write-Output '== Authenticode Signing (Executables) =='
    $signScript = Join-Path $Root 'tools_src\sign_file.ps1'
    foreach ($b in @('YomiGameModLauncher-x86.exe','YomiGameModLauncher-x64.exe','YomiGameModLauncher-arm64.exe','YomiLoader64.exe','tools\FpsUnlock\unlockfps.exe')) {
        & $signScript -File (Join-Path $Root "build\$b") -Root $Root
    }

    Write-Output ''
    Write-Output '== DLL Import Audit =='
    $bad = $false
    foreach ($b in @('YomiGameModLauncher-x86.exe','YomiGameModLauncher-x64.exe','YomiLoader64.exe','tools\FpsUnlock\unlockfps.exe')) {
        Write-Output "--- $b ---"
        $lines = & $Objdump -p (Join-Path $Root "build\$b") | Select-String 'DLL Name:' | ForEach-Object { $_.Line.Trim() }
        $lines | ForEach-Object { Write-Output $_ }
        if ($lines | Where-Object { $_ -match 'api-ms-win|ucrtbase' }) {
            Write-Output "[WARN] $b imports api-ms-win or ucrtbase!"
            $bad = $true
        }
    }
    Write-Output '--- YomiGameModLauncher-arm64.exe (via dumpbin /imports) ---'
    $tmpDb = Join-Path $env:TEMP 'yomi_db.bat'
    [System.IO.File]::WriteAllText($tmpDb, ("@echo off`r`ncall `"$VsBuild\vcvars64.bat`" >nul`r`ndumpbin /nologo /imports `"$Root\build\YomiGameModLauncher-arm64.exe`"`r`n"), [System.Text.Encoding]::ASCII)
    & cmd.exe /c "`"$tmpDb`"" | Select-String '\.dll' | ForEach-Object { $_.Line.Trim() }
    Remove-Item $tmpDb -Force -ErrorAction SilentlyContinue
    if (-not $bad) { Write-Output '[OK] Zero api-ms-win-* or ucrtbase.dll imports in x86/x64/loader.' }

    $build7z = Join-Path $Root 'build\7z'
    New-Item -ItemType Directory -Force -Path $build7z | Out-Null
    Copy-Item -Force (Join-Path $Root 'third_party\7zip\bin\x64\7zz.exe') (Join-Path $build7z '7zz.exe')
    Copy-Item -Force (Join-Path $Root 'third_party\7zip\License.txt') (Join-Path $build7z 'License.txt')

    # 0.1.0: WebView2Loader.dll (Microsoft.Web.WebView2, BSD-3-Clause) next to each exe; loaded dynamically (Win7 still starts)
    foreach ($wa in @('x86','x64','arm64')) {
        $wsrc = Join-Path $Root "third_party\webview2\$wa\WebView2Loader.dll"
        if (Test-Path $wsrc) { $wdst = Join-Path $Root "build\webview2\$wa"; New-Item -ItemType Directory -Force -Path $wdst | Out-Null; Copy-Item -Force $wsrc $wdst }
        else { Write-Output "[WARN] missing $wsrc (in-app browser falls back to the system browser)" }
    }

    $buildOrfix = Join-Path $Root 'build\tools\ORFix'
    New-Item -ItemType Directory -Force -Path $buildOrfix | Out-Null
    Copy-Item -Force (Join-Path $Root 'tools\ORFix\*') $buildOrfix

    Write-Output ''
    Write-Output '== Selftest =='
    $p64 = Start-Process -FilePath (Join-Path $Root 'build\YomiGameModLauncher-x64.exe') -ArgumentList '--selftest --exit' -Wait -PassThru
    Write-Output "[selftest-x64] exit=$($p64.ExitCode)"
    $p86 = Start-Process -FilePath (Join-Path $Root 'build\YomiGameModLauncher-x86.exe') -ArgumentList '--selftest --exit' -Wait -PassThru
    Write-Output "[selftest-x86] exit=$($p86.ExitCode)"
    $logFile = Get-ChildItem (Join-Path $env:LOCALAPPDATA 'YomiGameModLauncher\Logs\yomi-*.log') | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if ($logFile) {
        Get-Content $logFile.FullName -Encoding UTF8 | Select-String 'SELFTEST FAIL' | ForEach-Object { '[FAIL] ' + $_.Line }
        Get-Content $logFile.FullName -Encoding UTF8 | Select-String 'SELFTEST|Extensions:' | Select-Object -Last 100 | ForEach-Object { $_.Line }
        Copy-Item -Force $logFile.FullName (Join-Path $Root 'build\selftest_full.log')
    }
    if ($p64.ExitCode -ne 0 -or $p86.ExitCode -ne 0) { throw "Selftest failed (x64=$($p64.ExitCode), x86=$($p86.ExitCode))" }
}

if ($Mode -ne 'build') {
    Write-Output ''
    Write-Output "== Packaging $V =="
    foreach ($oldV in @('0.0.1','0.0.2','0.0.3','0.0.4','0.0.5','0.0.5.1','0.0.6','0.0.7','0.0.8','0.0.9')) {
        $oldDir = Join-Path $Root "Output\old_$oldV"
        New-Item -ItemType Directory -Force -Path $oldDir | Out-Null
        Get-ChildItem (Join-Path $Root 'Output') -File | Where-Object {
            ($_.Name -like "*-$oldV-*" -or $_.Name -like "*-$oldV.*" -or $_.Name -like "*_v$oldV.*") -and ($oldV -eq '0.0.5.1' -or $_.Name -notlike '*0.0.5.1*')
        } | ForEach-Object {
            Move-Item -Force $_.FullName $oldDir
            Write-Output "[archive-old] Moved $($_.Name) -> Output\old_$oldV\"
        }
    }
    $oldTestCer = Join-Path $Root 'Output\YomiHub-Project-Test.cer'
    if (Test-Path $oldTestCer) {
        $old002Dir = Join-Path $Root 'Output\old_0.0.2'
        New-Item -ItemType Directory -Force -Path $old002Dir | Out-Null
        Move-Item -Force $oldTestCer $old002Dir
        Write-Output '[archive-old] Moved YomiHub-Project-Test.cer -> Output\old_0.0.2\'
    }

    $makensis = @(
        'C:\Program Files (x86)\NSIS\makensis.exe',
        'C:\Program Files\NSIS\makensis.exe',
        (Join-Path $Root 'tools\nsis\makensis.exe')
    ) | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $makensis) { throw 'makensis.exe not found' }
    Write-Output "[nsis] Using $makensis"
    $signScript = Join-Path $Root 'tools_src\sign_file.ps1'
    Push-Location (Join-Path $Root 'installer')
    & $makensis -V2 "/DSIGN_SCRIPT=$signScript" YomiGameModLauncher.nsi 2>&1 | ForEach-Object { "$_" }
    $nsisRc = $LASTEXITCODE
    Pop-Location
    if ($nsisRc -ne 0) { throw "NSIS failed ($nsisRc)" }
    $setupInfo = Get-Item (Join-Path $Root "Output\YomiGameModLauncher-$V-Setup.exe")
    Write-Output "[nsis] Built $($setupInfo.Name) ($($setupInfo.Length) bytes)"

    & (Join-Path $Root 'tools_src\package_win.ps1') -Root $Root

    foreach ($a in @('x86','x64','arm64')) {
        Copy-Item -Force (Join-Path $Root "build\YomiGameModLauncher-$a.exe") (Join-Path $Root "appx\stage\$a\YomiGameModLauncher.exe")
        Copy-Item -Force (Join-Path $Root 'build\YomiLoader64.exe') (Join-Path $Root "appx\stage\$a\YomiLoader64.exe")
        $stageDocs = Join-Path $Root "appx\stage\$a\docs"
        New-Item -ItemType Directory -Force -Path $stageDocs | Out-Null
        Copy-Item -Force (Join-Path $Root 'docs\EXTENSION_GUIDE.html') (Join-Path $stageDocs 'EXTENSION_GUIDE.html')
        $stage7z = Join-Path $Root "appx\stage\$a\7z"
        New-Item -ItemType Directory -Force -Path $stage7z | Out-Null
        Copy-Item -Force (Join-Path $Root "third_party\7zip\bin\$a\7zz.exe") (Join-Path $stage7z '7zz.exe')
        Copy-Item -Force (Join-Path $Root 'third_party\7zip\License.txt') (Join-Path $stage7z 'License.txt')
        $stageOrfix = Join-Path $Root "appx\stage\$a\tools\ORFix"
        New-Item -ItemType Directory -Force -Path $stageOrfix | Out-Null
        Copy-Item -Force (Join-Path $Root 'tools\ORFix\ORFix.ini') (Join-Path $stageOrfix 'ORFix.ini')
        Copy-Item -Force (Join-Path $Root 'tools\ORFix\LICENSE') (Join-Path $stageOrfix 'LICENSE')
        Copy-Item -Force (Join-Path $Root 'tools\ORFix\README.txt') (Join-Path $stageOrfix 'README.txt')
        $wv = Join-Path $Root "third_party\webview2\$a\WebView2Loader.dll"
        if (Test-Path $wv) { Copy-Item -Force $wv (Join-Path $Root "appx\stage\$a\WebView2Loader.dll") }
        $stageFps = Join-Path $Root "appx\stage\$a\tools\FpsUnlock"
        New-Item -ItemType Directory -Force -Path $stageFps | Out-Null
        Copy-Item -Force (Join-Path $Root 'build\tools\FpsUnlock\*') $stageFps
    }
    & cmd.exe /c "`"$Root\appx\BUILD_APPXBUNDLE.bat`"" 2>&1 | ForEach-Object { "$_" }
    Get-Content (Join-Path $Root 'appx\build_appx_log.txt') | ForEach-Object { $_ }
    $bundlePath = Join-Path $Root "Output\YomiGameModLauncher-$V.appxbundle"
    if (-not (Test-Path $bundlePath)) { throw 'Missing .appxbundle' }
    # 0.0.9: MSI (WiX 3.14, GitHub Copilot installer\wix + tools_src\build_msi.ps1) via tools_src\make_msi_0.0.9.ps1 (also runnable alone: BUILD_MSI_0.0.9.bat)
    & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Root 'tools_src\make_msi_0.0.9.ps1') -Root $Root -Version $V 2>&1 | ForEach-Object { "$_" }

    Write-Output ''
    Write-Output "== Output $V Checksums =="
    Get-ChildItem (Join-Path $Root 'Output') -File | Sort-Object Name | ForEach-Object {
        $h = (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower()
        Write-Output ("{0} | {1} bytes | {2}" -f $_.Name, $_.Length, $h)
    }
}

Write-Output ''
Write-Output "==== BUILD_WIN_$V COMPLETED SUCCESSFULLY ===="