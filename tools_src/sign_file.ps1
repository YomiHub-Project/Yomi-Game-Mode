param(
    [Parameter(Mandatory=$true)][string]$File,
    [string]$Root = ''
)
$ErrorActionPreference = 'Stop'
if ([string]::IsNullOrEmpty($Root)) {
    $Root = Split-Path -Parent $PSScriptRoot
}

if (-not (Test-Path $File)) {
    throw "File to sign not found: $File"
}
$resolvedFile = (Resolve-Path $File).Path
$leaf = Split-Path -Leaf $resolvedFile

$signtool = 'C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\signtool.exe'
if (-not (Test-Path $signtool)) {
    $signtool = Get-ChildItem 'C:\Program Files (x86)\Windows Kits\10\bin\10.*\x64\signtool.exe' -ErrorAction SilentlyContinue |
        Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
}
if (-not $signtool -or -not (Test-Path $signtool)) {
    throw 'signtool.exe not found in Windows Kits 10'
}

$pfx = Join-Path $Root 'appx\cert\Yomi-Project.pfx'
$passFile = Join-Path $Root 'appx\cert\pfx_password_yomi.txt'
if (-not (Test-Path $pfx)) { throw "Missing PFX: $pfx" }
if (-not (Test-Path $passFile)) { throw "Missing password file: $passFile" }

$pass = (Get-Content $passFile -Raw -Encoding ASCII).Trim()
if ([string]::IsNullOrEmpty($pass)) { throw "Empty password in $passFile" }

$tsUrl = 'http://timestamp.digicert.com'
# 0.0.6 QA fix (Claude): with ErrorActionPreference=Stop, Windows PowerShell 5.1 turns signtool's stderr (merged by 2>&1) into a
# terminating NativeCommandError, so a failing timestamp server aborted the build before the no-timestamp retry. Native calls run
# with 'Continue' and are judged by $LASTEXITCODE only; a second timestamp server is tried before signing without /tr.
$prevEap = $ErrorActionPreference
$ErrorActionPreference = 'Continue'
$tsOut = & $signtool sign /fd SHA256 /f $pfx /p $pass /tr $tsUrl /td SHA256 $resolvedFile 2>&1
if ($LASTEXITCODE -ne 0) {
    $tsUrl2 = 'http://timestamp.sectigo.com'
    Write-Output "[WARN] Timestamp failed for $leaf ($tsUrl), trying $tsUrl2"
    $tsOut = & $signtool sign /fd SHA256 /f $pfx /p $pass /tr $tsUrl2 /td SHA256 $resolvedFile 2>&1
}
if ($LASTEXITCODE -ne 0) {
    Write-Output "[WARN] Timestamp failed for $leaf ($tsUrl), retrying without /tr"
    $noTsOut = & $signtool sign /fd SHA256 /f $pfx /p $pass $resolvedFile 2>&1
    if ($LASTEXITCODE -ne 0) {
        $noTsOut | ForEach-Object { Write-Output "$_" }
        $ErrorActionPreference = $prevEap
        throw "signtool failed for $leaf (exit $LASTEXITCODE)"
    }
}
$ErrorActionPreference = $prevEap

$sig = Get-AuthenticodeSignature $resolvedFile
if (-not $sig.SignerCertificate) {
    throw "Signature verification failed (no SignerCertificate) for $leaf"
}
Write-Output ("[sign] Signed {0} | Subject={1} | Thumbprint={2} | Status={3}" -f $leaf, $sig.SignerCertificate.Subject, $sig.SignerCertificate.Thumbprint, $sig.Status)
