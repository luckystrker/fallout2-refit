#Requires -Version 7.0
[CmdletBinding()]
param(
    [string]$Compiler = $env:SSLC,
    [switch]$TestGame
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
if (!$Compiler) { $Compiler = (Get-Command sslc.exe -ErrorAction Stop).Source }
$Compiler = (Resolve-Path -LiteralPath $Compiler).Path
$stage = Join-Path $root 'build'
$dest = Join-Path $stage 'mods/Refit.dat/scripts'
New-Item -ItemType Directory -Force -Path $dest | Out-Null
# The Russian localization reads single-byte strings. Fail rather than emit '?'.
$encoding = [Text.Encoding]::GetEncoding(1251, [Text.EncoderFallback]::ExceptionFallback, [Text.DecoderFallback]::ExceptionFallback)
$code = Get-Content -LiteralPath "$root/src/gl_refit.ssl" -Raw -Encoding utf8
[IO.File]::WriteAllText("$stage/gl_refit.ssl", $code, $encoding)
Push-Location $stage
try {
    $output = 'gl_refit-' + [guid]::NewGuid().ToString('N') + '.int'
    & $Compiler -q -p -O1 gl_refit.ssl -o $output
    if ($LASTEXITCODE -ne 0 -or !(Test-Path $output) -or (Get-Item $output).Length -lt 100) {
        throw 'SSLC failed. No files installed.'
    }
    Move-Item -Force -LiteralPath $output -Destination "$dest/gl_refit.int"
} finally { Pop-Location }
if ($TestGame) {
    $mods = Join-Path $root '.local/game/mods'
    if (!(Test-Path "$mods/../fallout2.exe")) { throw 'Run New-TestGame.ps1 first' }
    New-Item -ItemType Directory -Force -Path "$mods/Refit.dat/scripts" | Out-Null
    Copy-Item -LiteralPath "$dest/gl_refit.int" -Destination "$mods/Refit.dat/scripts/gl_refit.int" -Force
    $order = Join-Path $mods 'mods_order.txt'
    if (!(Test-Path $order) -or !(Select-String -LiteralPath $order -Pattern '^\s*Refit\.dat\s*$' -Quiet)) {
        [IO.File]::AppendAllText($order, "`r`nRefit.dat`r`n", [Text.Encoding]::ASCII)
    }
}
Get-Item -LiteralPath "$dest/gl_refit.int" | Select-Object FullName,Length
