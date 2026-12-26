# Run after build.cmd, from any folder. Only the EXE goes into the portable archive.
$ErrorActionPreference = 'Stop'
Push-Location -LiteralPath $PSScriptRoot
try {
    $exe = '.\release\RakoPerformanceMonitor.exe'
    $zip = '.\RakoPerformanceMonitor-portable-x64.zip'
    $source = '.\RakoPerformanceMonitor-source.zip'
    $items = 'src','installer','resources','tests','docs','README.md','build.cmd','package.ps1','CMakeLists.txt'
    Compress-Archive -LiteralPath $exe -DestinationPath $zip -Force
    Compress-Archive -LiteralPath $items -DestinationPath $source -Force
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $zip).Path)
    try {
        if ($archive.Entries.Count -ne 1 -or $archive.Entries[0].FullName -ne 'RakoPerformanceMonitor.exe') {
            throw 'Unexpected portable archive content'
        }
        $stream = $archive.Entries[0].Open()
        try {
            $actual = (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash
            if ($actual -ne (Get-FileHash -LiteralPath $exe).Hash) { throw 'Archive verification failed' }
        } finally { $stream.Dispose() }
    } finally { $archive.Dispose() }
    $artifacts = @($exe,$zip,$source)
    $version = (Get-Item -LiteralPath $exe).VersionInfo.ProductVersion
    $setup = ".\RakoPerformanceMonitor-Setup-$version-x64.exe"
    if (Test-Path -LiteralPath $setup) { $artifacts += $setup }
    Get-FileHash -LiteralPath $artifacts -Algorithm SHA256 | ForEach-Object {
        '{0}  {1}' -f $_.Hash,(Split-Path -Leaf $_.Path)
    } | Set-Content -LiteralPath SHA256SUMS.txt -Encoding ascii
    Get-Item -LiteralPath $artifacts | Select-Object Name,Length
} finally { Pop-Location }
