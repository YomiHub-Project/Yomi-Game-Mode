# 0.1.1 (Antigravity): update GitHub "About" (description, website, topics) of the 20 project repos from QA\about_011.json.
# Run by the project owner or local agent (double-click QA\42_CAP_NHAT_ABOUT_011.bat). Uses the git credential stored on this machine; the token is never printed.
$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$git = 'C:\Program Files\Git\cmd\git.exe'; if (-not (Test-Path $git)) { $git = 'git' }
$cred = "protocol=https`nhost=github.com`n`n" | & $git credential fill
$token = ($cred | Where-Object { $_ -like 'password=*' }) -replace '^password=', ''
if (-not $token) { throw 'No GitHub credential stored for github.com (sign in with GitHub Desktop first).' }
$h = @{ Authorization = "token $token"; Accept = 'application/vnd.github+json'; 'User-Agent' = 'Yomi-Game-Mod-Launcher-QA' }
$items = Get-Content -Raw -Encoding UTF8 (Join-Path $PSScriptRoot 'about_011.json') | ConvertFrom-Json
$log = Join-Path $PSScriptRoot 'about_011_log.txt'; "About update $(Get-Date -Format s)" | Out-File $log -Encoding utf8
foreach ($i in $items) {
    $u = "https://api.github.com/repos/YomiHub-Project/$($i.repo)"
    $body = @{ description = $i.description; homepage = $i.homepage } | ConvertTo-Json -Compress
    try {
        Invoke-RestMethod -Method Patch -Uri $u -Headers $h -Body ([Text.Encoding]::UTF8.GetBytes($body)) -ContentType 'application/json; charset=utf-8' | Out-Null
        $tb = @{ names = @($i.topics) } | ConvertTo-Json -Compress
        Invoke-RestMethod -Method Put -Uri "$u/topics" -Headers $h -Body ([Text.Encoding]::UTF8.GetBytes($tb)) -ContentType 'application/json; charset=utf-8' | Out-Null
        "[OK]   $($i.repo)" | Tee-Object -FilePath $log -Append
    } catch { "[FAIL] $($i.repo): $($_.Exception.Message)" | Tee-Object -FilePath $log -Append }
}
"DONE" | Tee-Object -FilePath $log -Append
