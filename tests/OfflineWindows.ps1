# Run after build.cmd, with the launcher and overlay closed. No game required.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (Get-Process -Name '原野手记','DQM4-Overlay','DQM4-Overlay-route','DragonQuestMonsters4-Win64-Shipping' -ErrorAction SilentlyContinue) {
    throw 'Close the helper and game before running this test.'
}
$stage = Join-Path $root ('build\offline-test-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path (Join-Path $stage 'build') -Force | Out-Null
New-Item -ItemType File -Path (Join-Path $stage 'isolated-test') | Out-Null
Copy-Item -LiteralPath (Join-Path $root '原野手记.exe') -Destination $stage
Copy-Item -LiteralPath (Join-Path $root 'build\DQM4-Overlay.exe') -Destination (Join-Path $stage 'build')
Copy-Item -LiteralPath (Join-Path $root 'data') -Destination $stage -Recurse
$program = Join-Path $stage 'OfflineWindows.exe'
& "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /optimize+ /warnaserror+ /codepage:65001 /r:System.Drawing.dll /r:System.Windows.Forms.dll "/out:$program" (Join-Path $PSScriptRoot 'OfflineWindows.cs')
if ($LASTEXITCODE) { throw 'Offline window test compilation failed' }
$outLog = Join-Path $stage 'stdout.log'
$errLog = Join-Path $stage 'stderr.log'
$test = Start-Process -FilePath $program -WorkingDirectory $stage -WindowStyle Hidden -PassThru -RedirectStandardOutput $outLog -RedirectStandardError $errLog
$null = $test.Handle
if (-not $test.WaitForExit(150000)) { throw "Offline window test timed out, logs in $stage" }
$test.WaitForExit()
$test.Refresh()
Get-Content -LiteralPath $outLog,$errLog -Encoding UTF8
if ($test.ExitCode -ne 0) { throw "Offline window test failed, logs in $stage" }
