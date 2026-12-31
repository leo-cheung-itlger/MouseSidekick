param([ValidateSet('remap', 'diagnose', 'check', 'test')][string]$Mode = 'remap')
$ErrorActionPreference = 'Stop'
$projectPath = Split-Path -Parent $PSScriptRoot
$candidates = @(
    'C:\Program Files\AutoHotkey\AutoHotkeyU64.exe',
    'C:\Program Files\AutoHotkey\AutoHotkey.exe',
    "$env:LOCALAPPDATA\Programs\AutoHotkey\AutoHotkeyU64.exe"
)
$ahkPath = $candidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if (!$ahkPath) {
    throw 'AutoHotkey 1.1 was not found. Install it from the official AutoHotkey website.'
}
$version = (Get-Item -LiteralPath $ahkPath).VersionInfo.ProductVersion
if ($version -notmatch '^1\.1\.') {
    throw "This project requires AutoHotkey 1.1; found $version at $ahkPath."
}
$scriptPath = Join-Path $projectPath 'MouseSidekick.ahk'
if ($Mode -eq 'test') { $scriptPath = Join-Path $projectPath 'tests\gestures.ahk' }
$arguments = @('/ErrorStdOut', '/CP65001', "`"$scriptPath`"")
if ($Mode -eq 'diagnose') { $arguments += '--diagnose' }
if ($Mode -eq 'check') { $arguments += '--check' }
if ($Mode -in @('check', 'test')) {
    $workPath = Join-Path $projectPath 'work'
    New-Item -ItemType Directory -Path $workPath -Force | Out-Null
    $stdoutPath = Join-Path $workPath "$Mode.stdout.log"
    $stderrPath = Join-Path $workPath "$Mode.stderr.log"
    $process = Start-Process -FilePath $ahkPath -ArgumentList $arguments -WorkingDirectory $projectPath -WindowStyle Hidden -PassThru -Wait -RedirectStandardOutput $stdoutPath -RedirectStandardError $stderrPath
    Get-Content -LiteralPath $stdoutPath
    Get-Content -LiteralPath $stderrPath
    exit $process.ExitCode
}
Start-Process -FilePath $ahkPath -ArgumentList $arguments -WorkingDirectory $projectPath -WindowStyle Hidden
