# For disposable Windows CI runners only. Exercise a fresh per-user installation.
param([switch]$Telemetry)
$ErrorActionPreference = 'Stop'
if (!$IsWindows -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted') { throw 'Requires hosted Windows CI' }
$target = Join-Path $env:RUNNER_TEMP ([guid]::NewGuid().ToString())
$edition = if ($Telemetry) { 'Telemetry' } else { 'Multimedia' }
$dist = if ($Telemetry) { 'dist' } else { 'dist/desktop' }
$setup = Get-Item "$PSScriptRoot/../$dist/*-$edition-setup.exe"
$expected = (Get-FileHash $setup.FullName).Hash.ToLowerInvariant() + '  ' + $setup.Name
if ((Get-Content "$($setup.FullName).sha256" -Raw).Trim() -cne $expected) { throw 'Installer checksum mismatch' }
$shortcut = Join-Path ([Environment]::GetFolderPath('Programs')) "NETRA - 1 ($edition).lnk"
function Test-Exit([string]$File, [string]$Arguments) {
    $child = Start-Process -FilePath $File -ArgumentList $Arguments -PassThru
    if (!$child.WaitForExit(90000)) { $child.Kill($true); throw "$File timed out" }
    if ($child.ExitCode) { throw "$File failed with $($child.ExitCode)" }
}
Test-Exit $setup.FullName "/VERYSILENT /NORESTART /SUPPRESSMSGBOXES /DIR=`"$target`" /TASKS=desktopicon"
try {
    $env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
    foreach ($key in 'QML_IMPORT_PATH','QML2_IMPORT_PATH','QT_PLUGIN_PATH','GST_PLUGIN_PATH','GST_PLUGIN_SYSTEM_PATH') {
        [Environment]::SetEnvironmentVariable($key,$null)
    }
    if (!(Test-Path -LiteralPath $shortcut)) { throw 'Missing Start menu shortcut' }
    $env:QT_QUICK_BACKEND = 'software'
    $smoke = if ($Telemetry) { '--desktop --smoke-test --scenario normal --seed 42' } else { '--desktop --media-smoke-test' }
    Test-Exit "$target/gcs.exe" $smoke
} finally {
    Test-Exit "$target/unins000.exe" '/VERYSILENT /NORESTART /SUPPRESSMSGBOXES'
}
if (Test-Path "$target/gcs.exe") { throw 'Uninstall left the executable behind' }
if (Test-Path -LiteralPath $shortcut) { throw 'Uninstall left the shortcut behind' }
