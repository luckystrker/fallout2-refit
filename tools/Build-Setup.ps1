#Requires -Version 7.0
[CmdletBinding()]
param([switch]$TestBuild)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
. "$root/tools/NativeFiles.ps1"
$spec = Test-RefitFiles $root
$version = (Get-Content -LiteralPath "$root/VERSION" -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Expected a numeric x.y.z version.' }

$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = & $vswhere -latest -version '[17,18)' -products '*' -requires Microsoft.Component.MSBuild -property installationPath
$csc = "$vs/MSBuild/Current/Bin/Roslyn/csc.exe"
if (!$vs -or !(Test-Path -LiteralPath $csc)) { throw 'Visual Studio 2022 with the Roslyn C# compiler is required.' }
$fx = "$env:windir\Microsoft.NET\Framework64\v4.0.30319"
$references = foreach ($lib in 'mscorlib','System','System.Core','Microsoft.CSharp','System.Drawing','System.Windows.Forms') {
    "/reference:$fx\$lib.dll"
}
$build = "$root/build/setup"
$null = [IO.Directory]::CreateDirectory($build)
$null = [IO.Directory]::CreateDirectory("$root/build/release")
$stamp = @"
using System.Reflection;
[assembly: AssemblyTitle("Fallout 2 Refit Setup")]
[assembly: AssemblyProduct("Fallout 2 Refit")]
[assembly: AssemblyDescription("Fallout 2 Refit installation, update and recovery")]
[assembly: AssemblyVersion("$version.0")]
[assembly: AssemblyFileVersion("$version.0")]
[assembly: AssemblyInformationalVersion("$version")]
namespace Refit
{
    internal static class Stamp
    {
        public const string Version = "$version";
        public const string Library = "$($spec.library)";
        public const string Settings = "$($spec.settings)";
    }
}
"@
[IO.File]::WriteAllText("$build/Stamp.cs", $stamp, [Text.UTF8Encoding]::new($false))
[xml]$manifest = Get-Content -LiteralPath "$root/installer/app.manifest" -Raw
$manifest.assembly.assemblyIdentity.SetAttribute("version", "$version.0")
$manifest.Save("$build/app.manifest")
$resources = @(
    "/win32manifest:$build/app.manifest"
    "/win32icon:$root/installer/art/refit.ico"
    "/resource:$root/installer/art/wasteland.jpg,wasteland"
    "/resource:$root/installer/art/wordmark.png,wordmark"
    "/resource:$root/build/native/ddraw.dll,engine"
    "/resource:$root/build/native/Refit.ini,settings"
    "/resource:$root/LICENSE,license"
)
$sources = @("$build/Stamp.cs") + @(Get-ChildItem -LiteralPath "$root/installer" -Filter '*.cs' -File | Sort-Object Name | ForEach-Object FullName)
$out = "$root/build/release/Fallout2-Refit-Setup.exe"
$mode = @('/target:winexe','/main:Refit.Program')
if ($TestBuild) {
    $out = "$build/SetupChecks.exe"
    $mode = @('/target:exe','/main:Refit.SetupChecks','/define:TEST_SETUP')
    $sources += "$root/tests/SetupChecks.cs"
}
& $csc /nologo /noconfig /nostdlib+ /langversion:7.3 /deterministic+ /optimize+ /debug- /platform:anycpu /utf8output /codepage:65001 /warnaserror+ @references @resources @mode "/out:$out" @sources
if ($LASTEXITCODE -ne 0) { throw "Setup compile failed ($LASTEXITCODE)." }
Write-Host "Setup $version -> $out"
Get-FileHash -LiteralPath $out | Format-List Hash
