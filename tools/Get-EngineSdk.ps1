#Requires -Version 7.0
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$dir = Join-Path (Split-Path $PSScriptRoot) '.local'
$null = [IO.Directory]::CreateDirectory($dir)
# Pinned source trees. These are build inputs only. Never distribute the SDK with a mod.
function Get-RefitSource([string]$Name, [string]$Url, [string]$Revision, [string[]]$Folders) {
    $path = Join-Path $dir $Name
    if (!(Test-Path -LiteralPath $path)) {
        git init -q "$path"
        if ($LASTEXITCODE) { throw "git init failed for $Name" }
        git -C "$path" remote add origin $Url
        if ($LASTEXITCODE) { throw "git remote failed for $Name" }
    }
    $head = git -C "$path" rev-parse --verify --quiet HEAD
    if ($head -and $head -ne $Revision) { throw "Existing $Name is at a different revision. Left untouched." }
    if (!$head) {
        git -C "$path" fetch --depth 1 --filter=blob:none origin $Revision
        if ($LASTEXITCODE) { throw "git fetch failed for $Name" }
        if ($Folders) {
            git -C "$path" sparse-checkout set @Folders
            if ($LASTEXITCODE) { throw "sparse checkout failed for $Name" }
        }
        git -C "$path" checkout --quiet --detach $Revision
        if ($LASTEXITCODE) { throw "git checkout failed for $Name" }
    }
}
Get-RefitSource sfall https://github.com/sfall-team/sfall.git 82f6b04e3b9f3bbaa177fc66b1231dd8f7c25377
Get-RefitSource DXSDK https://github.com/NovaRain/DXSDK_Collection.git 61827822ad945fac5acb3123ab00c378654bfcd7 @(
    'DXSDK_Jun2010/Include','DXSDK_Jun2010/Lib/x86','DXSDK_Aug2007/Lib/x86','DXSDK_Feb2010/Lib/x86'
)
Copy-Item "$dir/DXSDK/DXSDK_Aug2007/Lib/x86/dinput.lib" "$dir/DXSDK/DXSDK_Jun2010/Lib/x86/" -Force
Copy-Item "$dir/DXSDK/DXSDK_Feb2010/Lib/x86/ddraw.lib" "$dir/DXSDK/DXSDK_Jun2010/Lib/x86/" -Force
