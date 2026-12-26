param([Parameter(Mandatory)][string]$Stage,[Parameter(Mandatory)][string]$TestId,[Parameter(Mandatory)][string]$Original)
$ErrorActionPreference = 'Stop'
$expected = Join-Path (Split-Path -Parent $PSScriptRoot) "build\setup-test-$TestId"
if ($TestId -notmatch '^[0-9a-f]{32}$' -or $Stage -ne $expected) { throw 'Invalid test directory' }
$reg = "HKCU:\Software\RakoSetupTest-$TestId"
$setup = Join-Path $Stage 'RakoTestPackage.exe'
$app = Join-Path $Stage 'App\RakoPerformanceMonitor.exe'
$uninstall = Join-Path $Stage 'App\Uninstall-Rako.exe'
$settingsFile = Join-Path $Stage 'App\Rako.rako'
$link = Join-Path $Stage "Menu\Rako's Performance Monitor.lnk"
function Invoke-SetupTestProcess($file) {
    $p = Start-Process -FilePath $file -ArgumentList '/S' -WindowStyle Hidden -PassThru -Wait
    if ($p.ExitCode -ne 0) { throw "$file exited with $($p.ExitCode)" }
}
function Confirm-SetupTest($pass,$label) {
    if (!$pass) { throw "FAIL $label" }
    Write-Output "PASS $label"
}
Write-Output "Test location $Stage"
Invoke-SetupTestProcess $setup
Confirm-SetupTest ((Get-FileHash -LiteralPath $app).Hash -eq (Get-FileHash -LiteralPath $Original).Hash) 'Installed EXE has the release SHA-256'
Confirm-SetupTest (!(Test-Path -LiteralPath $settingsFile)) 'No personal settings in package'
Confirm-SetupTest ((Get-ItemPropertyValue -LiteralPath $reg -Name 'InstallLocation') -eq (Split-Path -Parent $app)) 'Uninstall metadata'
$shell = New-Object -ComObject WScript.Shell
Confirm-SetupTest ((Test-Path -LiteralPath $link) -and $shell.CreateShortcut($link).TargetPath -eq $app) 'Start menu shortcut target'
if (!(Get-Process -Name 'RakoPerformanceMonitor' -ErrorAction SilentlyContinue)) {
    Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public static class RakoSetupCheck {
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string c,string title);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h,out uint id);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h,uint msg,IntPtr a,IntPtr b);
}
"@
    $p = Start-Process -FilePath $app -ArgumentList '/login' -WindowStyle Hidden -PassThru
    $procId = [uint32]0
    for ($i=0;$i -lt 100;$i++) {
        Start-Sleep -Milliseconds 100
        $hwnd = [RakoSetupCheck]::FindWindow('RakoMonitorHost','Rako')
        [void][RakoSetupCheck]::GetWindowThreadProcessId($hwnd,[ref]$procId)
        if ($procId -eq $p.Id) { break }
    }
    Confirm-SetupTest ($procId -eq $p.Id) 'Installed app started'
    [void][RakoSetupCheck]::PostMessage($hwnd,16,[IntPtr]::Zero,[IntPtr]::Zero)
    Confirm-SetupTest ($p.WaitForExit(10000) -and $p.ExitCode -eq 0) 'Installed app exited cleanly'
} else {
    Write-Output 'SKIP launch because a user instance is running'
    Set-Content -LiteralPath $settingsFile -Value 'test preservation'
}
$before=(Get-FileHash -LiteralPath $settingsFile).Hash
Invoke-SetupTestProcess $setup
Confirm-SetupTest ((Get-FileHash -LiteralPath $settingsFile).Hash -eq $before) 'Reinstall preserved settings'
Invoke-SetupTestProcess $uninstall
for ($i=0;$i -lt 50 -and (Test-Path -LiteralPath $uninstall);$i++) { Start-Sleep -Milliseconds 100 }
Confirm-SetupTest (!(Test-Path -LiteralPath $link) -and !(Test-Path -LiteralPath $reg)) 'Shortcut and uninstall metadata removed'
Confirm-SetupTest (!(Test-Path -LiteralPath $app) -and !(Test-Path -LiteralPath $uninstall)) 'Installed binaries removed'
Confirm-SetupTest ((Get-FileHash -LiteralPath $settingsFile).Hash -eq $before) 'Uninstall preserved settings'

