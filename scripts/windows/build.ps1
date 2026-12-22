param([ValidateSet('debug','release')]$Mode='debug',[switch]$Test,[switch]$ProfileQml)
. "$PSScriptRoot/kit.ps1"
Get-Command cl.exe | Out-Null
Push-Location $root
try {
    $preset = "windows-$Mode"
    $profileFlag = if ($ProfileQml) { 'ON' } else { 'OFF' }
    cmake --preset $preset "-DGCS_QML_PROFILING=$profileFlag"
    if ($LASTEXITCODE) { throw 'Configure failed' }
    cmake --build --preset $preset --parallel 3
    if ($LASTEXITCODE) { throw 'Build failed' }
    if ($Test) {
        ctest --preset $preset
        if ($LASTEXITCODE) { throw 'Tests failed' }
    }
} finally { Pop-Location }
