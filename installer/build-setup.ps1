param([switch]$Verify)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$exe = Get-Item -LiteralPath (Join-Path $root 'release\RakoPerformanceMonitor.exe')
$version = $exe.VersionInfo.ProductVersion
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw "Bad version $version" }
$tools = Join-Path $root 'build\tools'
$compiler = Join-Path $tools 'nsis-3.13\Bin\makensis.exe'
if (!(Test-Path -LiteralPath $compiler)) {
    $zip = Join-Path $tools 'nsis-3.13.zip'
    if (!(Test-Path -LiteralPath $zip)) { throw 'Place the official nsis-3.13.zip in build\tools first. See README.md.' }
    if ((Get-FileHash -LiteralPath $zip).Hash -ne 'BA63DFFC4410EE89193E1CB5A41989991BD77C61068DA17E3156D136B7B0B3D8') { throw 'NSIS archive verification failed' }
    Expand-Archive -LiteralPath $zip -DestinationPath $tools
}
function New-RakoSetup([string[]]$Options) {
    & $compiler '/V2' '/WX' "/DVERSION=$version" @Options (Join-Path $PSScriptRoot 'Rako.nsi')
    if ($LASTEXITCODE -ne 0) { throw "NSIS compile failed ($LASTEXITCODE)" }
}
New-RakoSetup
$setup = Get-Item -LiteralPath (Join-Path $root "RakoPerformanceMonitor-Setup-$version-x64.exe")
$setup | Select-Object Name,Length
Write-Output ("SHA256 " + (Get-FileHash -LiteralPath $setup.FullName).Hash)
if ($Verify) {
    $id = [Guid]::NewGuid().ToString('N')
    $stage = (New-Item -ItemType Directory -Path (Join-Path $root "build\setup-test-$id")).FullName
    New-RakoSetup -Options @("/DTESTROOT=$stage","/DTESTID=$id")
    & (Join-Path $PSScriptRoot 'test-setup.ps1') -Stage $stage -TestId $id -Original $exe.FullName
}
