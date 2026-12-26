#Requires -Version 7.0
[CmdletBinding()]
param([switch]$Refresh,[ValidateSet('play','game','native')][string]$Profile='play',[int[]]$Inspect=@())
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$out=Join-Path $root '.local/visual'
$null=[IO.Directory]::CreateDirectory($out)
$game=Join-Path $root ".local/$Profile"
$art=Join-Path $out "$Profile.bin"
if ($Refresh -or !(Test-Path $art) -or (Get-Item "$PSScriptRoot/ReadArt.ps1").LastWriteTimeUtc -gt (Get-Item $art).LastWriteTimeUtc) {
    & "$PSScriptRoot/ReadArt.ps1" -Game $game -Destination "$art.partial"
    Move-Item -LiteralPath "$art.partial" -Destination $art -Force
}
$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = & $vswhere -latest -version '[17,18)' -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$tools=Join-Path $vs 'VC/Tools/MSVC'
$vc=Get-ChildItem $tools -Directory | Sort-Object Name -Descending | Select-Object -First 1 -ExpandProperty FullName
$sdk=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Windows Kits/10'
$v=Get-ChildItem "$sdk/Include" -Directory | Where-Object { Test-Path "$($_.FullName)/um/Windows.h" } | Sort-Object Name -Descending | Select-Object -First 1 -ExpandProperty Name
$cl=Join-Path $vc 'bin/Hostx64/x86/cl.exe'
if (!$v -or !(Test-Path $cl)) { throw 'Visual Studio 2022 Win32 build tools and Windows SDK required' }
$includes=@("/I$vc/include","/I$root/.local/engine","/I$root/.local/sfall/sfall","/I$root/tests","/I$root/engine")
$includes+=@('shared','um','ucrt','winrt') | ForEach-Object {"/I$sdk/Include/$v/$_"}
$libs=@("/LIBPATH:$vc/lib/x86","/LIBPATH:$sdk/Lib/$v/ucrt/x86","/LIBPATH:$sdk/Lib/$v/um/x86")
Push-Location $out
try {
    if (!$Inspect.Count -or !(Test-Path "$out/Render.exe") -or (Get-Item "$out/Render.exe").LastWriteTimeUtc -lt (Get-Item "$PSScriptRoot/Render.cpp").LastWriteTimeUtc) {
        & $cl /nologo /std:c++17 /EHsc /W3 /O1 /Gy /Gw /Zc:strictStrings- /source-charset:utf-8 /execution-charset:.1251 /DREFIT_PREVIEW /DNDEBUG /wd4005 /wd5208 @includes "$PSScriptRoot/Render.cpp" /Fe:Render.exe /link @libs /OPT:REF user32.lib gdi32.lib *> build.log
    if ($LASTEXITCODE) {
        Get-Content build.log | Select-Object -First 20
        throw 'Offline renderer build failed'
    }
    }
    # Optional real map fixture. Inflate only the named map into a private
    # test directory, never into the save folder. A fresh checkout can use
    # the synthetic two-floor map if that slot is unavailable.
    $savedMap=Join-Path $game 'data/savegame/slot01/kladwtwn.sav'
    $mapFixture=Join-Path $out 'Klamath.map'
    [IO.File]::WriteAllBytes($mapFixture,[byte[]]::new(0))
    if (Test-Path -LiteralPath $savedMap) {
        $inputFile=[IO.File]::OpenRead($savedMap)
        $mapFile=[IO.File]::Create($mapFixture)
        try {
            if ($inputFile.ReadByte() -eq 31 -and $inputFile.ReadByte() -eq 139) {
                $inputFile.Position=0
                $zip=[IO.Compression.GzipStream]::new($inputFile,[IO.Compression.CompressionMode]::Decompress,$true)
                try { $zip.CopyTo($mapFile) } finally {$zip.Dispose()}
            } else {$inputFile.Position=0; $inputFile.CopyTo($mapFile)}
        } finally { $inputFile.Dispose(); $mapFile.Dispose() }
    }
    & "$out/Render.exe" $art $game @Inspect
    if ($LASTEXITCODE) { throw "Renderer tests failed with $LASTEXITCODE" }
    Add-Type -AssemblyName System.Drawing
    $manifest=@{}
    $index=if ($Inspect.Count) { 'inspect.tsv' } else { 'frames.tsv' }
    foreach ($line in [IO.File]::ReadAllLines("$out/$index")) {
        $name,$width,$height=$line.Split("`t")
        if ($name -cnotmatch '^[a-z0-9-]+$' -or $manifest.ContainsKey($name)) { throw "Unexpected preview name ($name)" }
        $manifest[$name]=@([int]$width,[int]$height)
        $bmp=[Drawing.Bitmap]::FromFile("$out/$name.bmp")
        try {
            if (($bmp.Width -ne $width) -or ($bmp.Height -ne $height)) {throw "Wrong bitmap dimensions for $name"}
            if ($name -match '^(?:en-)?(?:map-quick|mask-)') {
                $pal=$bmp.Palette
                $pal.Entries[0]=[Drawing.Color]::Transparent
                $bmp.Palette=$pal
            }
            $bmp.Save("$out/$name.png",[Drawing.Imaging.ImageFormat]::Png)
        } finally { $bmp.Dispose() }
    }
    if (!$Inspect.Count) { & "$PSScriptRoot/Write-Review.ps1" -Frames $manifest }
} finally {Pop-Location}
