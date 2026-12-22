# Deploy only selected plugin families and their SDK import closure.
function Copy-MediaRuntime([string]$sdk, [string]$destination) {
    $dir = New-Item -ItemType Directory -Path "$destination/gstreamer-1.0"
    $pending = [Collections.Generic.Queue[string]]::new()
    $pending.Enqueue("$destination/gcs.exe")
    $scanner = "$sdk/libexec/gstreamer-1.0/gst-plugin-scanner.exe"
    if (!(Test-Path $scanner)) { $scanner = "$sdk/bin/gst-plugin-scanner.exe" }
    Copy-Item $scanner $destination
    $pending.Enqueue("$destination/gst-plugin-scanner.exe")
    foreach ($plugin in 'coreelements','app','videotestsrc','videoconvertscale','matroska','vpx',
                         'isomp4','videoparsersbad','openh264','mediafoundation') {
        $file = @("gst$plugin.dll","libgst$plugin.dll") |
            Where-Object { Test-Path "$sdk/lib/gstreamer-1.0/$_" } | Select-Object -First 1
        if (!$file) {
            if ($plugin -in 'openh264','mediafoundation') { Write-Warning "No $plugin"; continue }
            throw "Missing plugin $plugin"
        }
        Copy-Item "$sdk/lib/gstreamer-1.0/$file" $dir.FullName
        $pending.Enqueue("$($dir.FullName)/$file")
    }
    while ($pending.Count) {
        $imports = & dumpbin.exe /nologo /dependents $pending.Dequeue()
        if ($LASTEXITCODE) { throw 'Cannot inspect multimedia dependencies' }
        foreach ($line in $imports) {
            $dll = $line.Trim()
            if ($dll -match '^[\w.+-]+\.dll$' -and (Test-Path "$sdk/bin/$dll") -and
                !(Test-Path "$destination/$dll")) {
                Copy-Item "$sdk/bin/$dll" $destination
                $pending.Enqueue("$destination/$dll")
            }
        }
    }
}
