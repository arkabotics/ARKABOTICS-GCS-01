# Run in an elevated VS 2022 x64 PowerShell 7 developer shell.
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
if (!$env:GSTREAMER_1_0_ROOT_MSVC_X86_64 -and !(Test-Path 'C:\gstreamer\1.0\msvc_x86_64\include\gstreamer-1.0\gst\gst.h')) {
    $version = '1.26.10'
    foreach ($prefix in 'gstreamer-1.0','gstreamer-1.0-devel') {
        $name = "$prefix-msvc-x86_64-$version.msi"
        $path = Join-Path $env:TEMP "$([guid]::NewGuid())-$name"
        $url = "https://gstreamer.freedesktop.org/data/pkg/windows/$version/msvc/$name"
        try { Invoke-WebRequest $url -OutFile $path } catch { throw "Download of $name failed: $($_.Exception.Message)" }
        # Also match Microsoft's WinGet x64 runtime manifest for this SDK release.
        if ($prefix -eq 'gstreamer-1.0' -and
            (Get-FileHash $path -Algorithm SHA256).Hash -ne 'A863BF3FAA49E9F33BD3CC42967B473482D4DC98655ED95CBA1AC59F26FB0CFB') {
            throw "Unexpected SHA-256 for $name"
        }
        if ((Get-AuthenticodeSignature $path).Status -ne 'Valid') { throw "Cannot verify $name. Install the trusted MSVC SDK manually." }
        $proc = Start-Process msiexec.exe -Wait -PassThru -ArgumentList "/i `"$path`" /quiet /norestart ADDLOCAL=ALL"
        if ($proc.ExitCode -notin @(0,3010)) { throw "$name installation failed with $($proc.ExitCode)" }
        Remove-Item -LiteralPath $path
    }
    $env:GSTREAMER_1_0_ROOT_MSVC_X86_64 = [Environment]::GetEnvironmentVariable('GSTREAMER_1_0_ROOT_MSVC_X86_64','Machine')
}
. "$PSScriptRoot/kit.ps1"
foreach ($plugin in 'vp8dec','vp8enc','webmmux','fdsrc','fdsink','videotestsrc','appsink') {
    & gst-inspect-1.0.exe $plugin | Out-Null
    if ($LASTEXITCODE) { throw "GStreamer is missing $plugin" }
}
