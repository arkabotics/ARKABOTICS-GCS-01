. "$PSScriptRoot/kit.ps1"
$mode = $env:GCS_BUILD ?? 'debug'
if ($mode -notin 'debug','release') { throw 'GCS_BUILD must be debug or release' }
$start = [Diagnostics.ProcessStartInfo]::new("$root/build/windows-$mode/bin/gcs.exe")
$start.UseShellExecute = $false
$start.ArgumentList.Add('--desktop')
foreach ($argument in $args) { $start.ArgumentList.Add($argument) }
$child = [Diagnostics.Process]::Start($start)
try {
    $child.WaitForExit()
    if ($child.ExitCode) { throw "Application exited with $($child.ExitCode)" }
} finally { $child.Dispose() }
