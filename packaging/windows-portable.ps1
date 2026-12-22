# Run with PowerShell 7 after a successful release preset build and test.
# This target is the Windows telemetry edition. Local media adapters require Linux.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if (!$IsWindows) { throw 'This packager requires Windows x64 and the matching MSVC Qt kit.' }
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build/release'
$cache = Get-Content "$build/CMakeCache.txt"
foreach ($setting in @('CMAKE_BUILD_TYPE:STRING=Release','GCS_MEDIA_GSTREAMER:BOOL=OFF',
        'GCS_ENABLE_ASAN:BOOL=OFF','GCS_ENABLE_UBSAN:BOOL=OFF','GCS_QML_PROFILING:BOOL=OFF')) {
    if ($cache -notcontains $setting) { throw "Unsupported build. Expected $setting" }
}
if (!$env:VCToolsRedistDir) { throw 'Run in an x64 Visual Studio 2022 developer shell.' }
$crt = Join-Path $env:VCToolsRedistDir 'x64/Microsoft.VC143.CRT'
$deploy = (Get-Command windeployqt.exe).Source
$name = 'arkabotics-gcs-0.15.0-research.1-windows-x64-telemetry'
$work = Join-Path $build ([guid]::NewGuid().ToString('N'))
$app = Join-Path $work $name
$dist = Join-Path $root 'dist'
New-Item -ItemType Directory -Force -Path $app,$dist | Out-Null
try {
    Copy-Item "$build/bin/gcs.exe" $app
    & $deploy --release --no-compiler-runtime --qmldir "$root/src/shell" --include-plugins qoffscreen,qsqlite --plugindir "$app/plugins" --qml-deploy-dir "$app/qml" "$app/gcs.exe"
    if ($LASTEXITCODE) { throw "windeployqt failed with exit code $LASTEXITCODE" }
    Copy-Item "$crt/*.dll" $app
    Copy-Item "$root/USER_GUIDE.md","$PSScriptRoot/WINDOWS-NOTICES.md" $app
    Copy-Item "$root/docs/release/licenses" $app -Recurse
    @('[Paths]', 'Prefix=.', 'Plugins=plugins', 'QmlImports=qml') |
        Set-Content "$app/qt.conf" -Encoding ascii
    [System.IO.Compression.ZipFile]::CreateFromDirectory($app, "$work/$name.zip",
        [System.IO.Compression.CompressionLevel]::Optimal, $true)
    Expand-Archive -LiteralPath "$work/$name.zip" -DestinationPath "$work/test"
    $test = Join-Path "$work/test" $name
    foreach ($file in @('gcs.exe','Qt6Core.dll','Qt6Gui.dll','Qt6Quick.dll','Qt6Qml.dll',
        'Qt6Sql.dll','plugins/sqldrivers/qsqlite.dll','plugins/platforms/qwindows.dll',
        'plugins/platforms/qoffscreen.dll','qml/QtQuick/Controls/Basic/qmldir',
        'msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll','qt.conf')) {
        if (!(Test-Path "$test/$file" -PathType Leaf)) { throw "Missing $file" }
    }
    # Launch the extracted app without inherited developer paths or Qt overrides.
    foreach ($platform in @('offscreen','windows')) {
        $start = [Diagnostics.ProcessStartInfo]::new("$test/gcs.exe", '--smoke-test --scenario normal --seed 42')
        $start.WorkingDirectory = $test
        $start.UseShellExecute = $false
        $start.Environment.Clear()
        foreach ($key in @('SystemRoot','WINDIR','TEMP','TMP','USERPROFILE','APPDATA','LOCALAPPDATA')) {
            $start.Environment[$key] = [Environment]::GetEnvironmentVariable($key)
        }
        $start.Environment['PATH'] = "$env:SystemRoot\System32;$env:SystemRoot"
        $start.Environment['QT_QPA_PLATFORM'] = $platform
        $start.Environment['QT_QUICK_BACKEND'] = 'software'
        $start.Environment['QT_QPA_FONTDIR'] = "$env:WINDIR\Fonts"
        $child = [Diagnostics.Process]::Start($start)
        try {
            if (!$child.WaitForExit(45000)) { $child.Kill($true); throw "Timeout on $platform" }
            if ($child.ExitCode) { throw "Smoke test on $platform failed with $($child.ExitCode)" }
        } finally { $child.Dispose() }
    }
    Copy-Item "$work/$name.zip" $dist -Force
    $digest = (Get-FileHash "$dist/$name.zip" -Algorithm SHA256).Hash.ToLowerInvariant()
    "$digest  $name.zip" | Set-Content "$dist/$name.zip.sha256" -Encoding ascii
    Write-Output "$dist/$name.zip"
} finally {
    Remove-Item -LiteralPath $work -Recurse -Force
}
