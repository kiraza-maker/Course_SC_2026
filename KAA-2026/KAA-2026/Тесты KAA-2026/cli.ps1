param([string]$Configuration = "Debug")
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$exe = Join-Path $root "$Configuration\KAA-2026.exe"
if (!(Test-Path $exe)) { throw "Build x86 first: $exe" }
$tmp = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString())
New-Item -ItemType Directory -Path $tmp | Out-Null
Copy-Item "$PSScriptRoot\ШАГ6 Генерация и библиотека\11 — Умножение перед сложением.kaa" "$tmp\input.kaa"
function Test-Diagnostic([int]$code, [string[]]$options) {
    $errorActionPreference = 'Continue'
    $lines = & $exe @options 2>&1
    if ($LASTEXITCODE -eq 0 -or ($lines -join ' ') -notmatch "KAA-$code\b") { throw "Expected KAA-$code, got $lines" }
    Write-Output "PASS KAA-$code"
}
Push-Location $tmp
try {
    Test-Diagnostic 100 @()
    Test-Diagnostic 104 @('-invalid')
    Test-Diagnostic 104 @('-in:input.kaa','-out:input.kaa')
    Test-Diagnostic 110 @('-in:missing.kaa')
    Test-Diagnostic 112 @('-in:input.kaa','-log:absent\test.log')
    Test-Diagnostic 114 @('-in:input.kaa','-out:absent\test.js')
} finally {
    Pop-Location
    Remove-Item -LiteralPath $tmp -Recurse -Force
}
