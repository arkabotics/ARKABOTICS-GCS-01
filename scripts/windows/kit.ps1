# Dot-sourced by the Windows developer commands.
$ErrorActionPreference = 'Stop'
if (!$IsWindows -or ![Environment]::Is64BitProcess) { throw 'Use x64 PowerShell 7 on Windows.' }
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$qt = $env:GCS_QT_PREFIX ?? $env:QT_ROOT_DIR ?? "$root/build/Qt/6.8.2/msvc2022_64"
$legacy = 'C:\gstreamer\1.0\msvc_x86_64'
$gst = $env:GSTREAMER_1_0_ROOT_MSVC_X86_64
if (!$gst) {
    $gst = if (Test-Path "$legacy/include/gstreamer-1.0/gst/gst.h") { $legacy } else {
        Join-Path $env:LOCALAPPDATA 'Programs\gstreamer\1.0\msvc_x86_64'
    }
}
foreach ($file in @("$qt/bin/Qt6Quick.dll","$gst/bin/gst-inspect-1.0.exe","$gst/include/gstreamer-1.0/gst/gst.h")) {
    if (!(Test-Path -LiteralPath $file)) { throw "Missing $file. Check the SDK paths or rerun setup.ps1." }
}
$env:GSTREAMER_1_0_ROOT_MSVC_X86_64 = $gst
$env:CMAKE_PREFIX_PATH = "$qt;$env:CMAKE_PREFIX_PATH"
$env:PATH = "$qt/bin;$gst/bin;$env:PATH"
