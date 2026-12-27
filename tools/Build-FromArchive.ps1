#Requires -Version 7.3
# Rebuild the release ZIP's already integrated sfall sources without a game,
# a Git working copy or a network connection. The SDK is supplied by the builder.
[CmdletBinding()]
param([string]$Sdk = $env:DXSDK_DIR)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$patched = "$root/patched/sfall"
if (!(Test-Path -LiteralPath "$patched/ddraw.vcxproj")) {
    throw 'This command needs Fallout2-Refit-Source.zip from Releases. In a Git checkout use tools/Build.ps1.'
}
if (!$Sdk) { $Sdk = "$root/.local/DXSDK/DXSDK_Jun2010" }
foreach ($required in 'Include/d3dx9.h','Lib/x86/dinput.lib','Lib/x86/ddraw.lib','Lib/x86/d3dx9.lib') {
    if (!(Test-Path -LiteralPath "$Sdk/$required")) { throw "Missing $required. Point -Sdk at a prepared DXSDK_Jun2010 tree (docs/build.en.md)." }
}
$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = & $vswhere -latest -version '[17,18)' -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Visual Studio 2022 with MSVC for Win32 is required' }
$oldDir = $env:DXSDK_DIR
$oldCL = $env:CL
try {
    $env:DXSDK_DIR = (Resolve-Path -LiteralPath $Sdk).Path.TrimEnd('\') + '\'
    $env:CL = '/MP6 /Zc:strictStrings- /wd4005'
    & "$vs/MSBuild/Current/Bin/MSBuild.exe" "$patched/ddraw.sln" /nologo /t:Build /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143 /p:WindowsTargetPlatformVersion=10.0 /p:PostBuildEventUseInBuild=false /verbosity:minimal
    if ($LASTEXITCODE) { throw 'Build failed' }
} finally {
    $env:DXSDK_DIR = $oldDir
    $env:CL = $oldCL
}
. "$PSScriptRoot/NativeFiles.ps1"
$package = "$root/build/native"
$null = [IO.Directory]::CreateDirectory($package)
Copy-Item -LiteralPath "$patched/Release/ddraw.dll","$root/patched/Refit.ini" -Destination $package -Force
[ordered]@{
    format = 1
    target = 'Fallout 2 1.02d'
    sfall = '4.5.2'
    sources = Get-RefitBuildStamp $root
    library = (Get-FileHash -LiteralPath "$package/ddraw.dll").Hash
    settings = (Get-FileHash -LiteralPath "$package/Refit.ini").Hash
} | ConvertTo-Json | Set-Content -LiteralPath "$package/build.json" -Encoding utf8NoBOM
& "$PSScriptRoot/Build-Setup.ps1"
