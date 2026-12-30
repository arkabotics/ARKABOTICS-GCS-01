# Run in a VS 2022 x64 PowerShell 7 developer shell.
$ErrorActionPreference = 'Stop'
if (!$IsWindows -or ![Environment]::Is64BitProcess) { throw 'Use x64 PowerShell 7 on Windows.' }
$root = (Resolve-Path "$PSScriptRoot/../..").Path
foreach ($tool in 'cl','cmake','python','ninja','ffmpeg') { Get-Command $tool | Out-Null }
if (!($env:GCS_QT_PREFIX ?? $env:QT_ROOT_DIR) -and !(Test-Path "$root/build/Qt/6.8.2/msvc2022_64/bin/Qt6Quick.dll")) {
    python -m venv "$root/build/aqt"
    if ($LASTEXITCODE) { throw 'Could not create the isolated Qt installer environment' }
    & "$root/build/aqt/Scripts/python.exe" -m pip install aqtinstall==3.2.1
    if ($LASTEXITCODE) { throw 'aqt installation failed' }
    & "$root/build/aqt/Scripts/aqt.exe" install-qt windows desktop 6.8.2 win64_msvc2022_64 -O "$root/build/Qt"
    if ($LASTEXITCODE) { throw 'Qt installation failed' }
}
# Reuse an existing developer SDK, otherwise install the unified 1.28 kit per user.
$userKit = Join-Path $env:LOCALAPPDATA 'Programs\gstreamer\1.0\msvc_x86_64'
if (!$env:GSTREAMER_1_0_ROOT_MSVC_X86_64 -and !(Test-Path 'C:\gstreamer\1.0\msvc_x86_64\include\gstreamer-1.0\gst\gst.h')) {
    if (!(Test-Path "$userKit/include/gstreamer-1.0/gst/gst.h")) {
        $version = '1.28.9'
        $name = "gstreamer-1.0-msvc-x86_64-$version.exe"
        $path = Join-Path $env:TEMP "$([guid]::NewGuid())-$name"
        $url = "https://gstreamer.freedesktop.org/data/pkg/windows/$version/msvc/$name"
        # Microsoft WinGet gstreamerproject.gstreamer 1.28.9, x64 user installer.
        $expected = 'CE4008705E8C6FE92803535B82FB3D6551E183F438E6EF26682AC4D0ACA61076'
        try {
            Invoke-WebRequest $url -OutFile $path
            if ((Get-FileHash $path -Algorithm SHA256).Hash -ne $expected) { throw "Unexpected SHA-256 for $name" }
            $status = (Get-AuthenticodeSignature $path).Status
            if ($status -ne 'Valid') { throw "Cannot verify $name ($status). Install the trusted MSVC SDK manually." }
            $proc = Start-Process $path -Wait -PassThru -ArgumentList '/CURRENTUSER /VERYSILENT /NORESTART /SUPPRESSMSGBOXES /TYPE=full'
            if ($proc.ExitCode) { throw "$name installation failed with $($proc.ExitCode)" }
        } finally {
            if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path }
        }
    }
    $env:GSTREAMER_1_0_ROOT_MSVC_X86_64 = $userKit
}
. "$PSScriptRoot/kit.ps1"
foreach ($plugin in 'vp8dec','vp8enc','webmmux','fdsrc','fdsink','videotestsrc','appsink') {
    & gst-inspect-1.0.exe $plugin | Out-Null
    if ($LASTEXITCODE) { throw "GStreamer is missing $plugin" }
}
