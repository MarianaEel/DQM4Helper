# Small, non-interactive checks. Keep build.cmd's complete release suite independent.
param([ValidateSet('quick','tree','lineup','curve','pan')][string]$Suite = 'quick')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$timer = [Diagnostics.Stopwatch]::StartNew()
Push-Location -LiteralPath $root
try {
    $out = 'build\checks'
    $exe = "$out\Controls-Tests.exe"
    $stamp = "$out\sources.txt"
    $log = "$out\$Suite.log"
    if (-not (Test-Path -LiteralPath $out)) { New-Item -ItemType Directory -Path $out | Out-Null }
    # Hash inputs, including filenames, so branch switches and restored mtimes
    # cannot reuse a stale build. Data tables are read anew by each test run.
    $files = @(Get-Item -LiteralPath 'build.cmd','tests\controls.cpp','provider\curve_refresh.hpp')
    $files += Get-ChildItem -LiteralPath 'src','include','tests' -Recurse -File -Filter '*.hpp'
    $signature = @("public=$env:DQM4_PUBLIC_BUILD cl=$env:CL post=$env:_CL_")
    $signature += $files | Sort-Object FullName | ForEach-Object {
        $_.FullName + ' ' + (Get-FileHash -LiteralPath $_.FullName).Hash
    }
    $cache = (Test-Path -LiteralPath $exe) -and (Test-Path -LiteralPath $stamp) -and
             (($signature -join '|') -ceq ((Get-Content -LiteralPath $stamp -Encoding UTF8) -join '|'))
    if (-not $cache) {
        & .\build.cmd checks *> "$out\compile.log"
        if ($LASTEXITCODE) {
            Get-Content -LiteralPath "$out\compile.log" -Tail 18
            throw "Compilation failed. See $out\compile.log"
        }
        Set-Content -LiteralPath $stamp -Value $signature -Encoding UTF8
    }
    # PowerShell 5 treats an assertion on stderr as a terminating PowerShell
    # error when redirected. Preserve the native diagnostic and exit code.
    try {
        $ErrorActionPreference = 'Continue'
        & $exe "--$Suite" *> $log
    } finally { $ErrorActionPreference = 'Stop' }
    if ($LASTEXITCODE) {
        Get-Content -LiteralPath $log -Tail 14
        throw "$Suite failed ($LASTEXITCODE). See $log"
    }
    $mode = if ($cache) { 'cached build' } else { 'rebuilt' }
    if ($Suite -eq 'pan') { Get-Content -LiteralPath $log | Where-Object { $_ -like 'Pan *' } }
    Write-Output ('PASS {0} | {1:N2}s | {2} | {3}' -f $Suite,$timer.Elapsed.TotalSeconds,$mode,$log)
} finally { Pop-Location }
