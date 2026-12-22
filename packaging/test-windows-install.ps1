# For disposable Windows CI runners only. Exercise a fresh per-user installation.
$ErrorActionPreference = 'Stop'
if (!$IsWindows -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted') { throw 'Requires hosted Windows CI' }
$target = Join-Path $env:RUNNER_TEMP ([guid]::NewGuid().ToString())
$setup = Get-Item "$PSScriptRoot/../dist/desktop/*-setup.exe"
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
    Test-Exit "$target/gcs.exe" '--desktop --media-smoke-test'
} finally {
    Test-Exit "$target/unins000.exe" '/VERYSILENT /NORESTART /SUPPRESSMSGBOXES'
}
if (Test-Path "$target/gcs.exe") { throw 'Uninstall left the executable behind' }
