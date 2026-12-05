<#
.SYNOPSIS
    Builds Laurel and, when needed, does a full rebuild before running tests.

.DESCRIPTION
    This machine's MSVC prints localised /showIncludes lines ("注意: 包含文件:"),
    so Ninja records no header dependencies (`ninja -t deps` shows 0). A normal
    incremental build can therefore link stale .obj files after a header edit.
    This script restores that missing safety net: whenever a header under src/ or
    tests/ is newer than the newest object file it falls back to --clean-first.

.EXAMPLE
    powershell -NoProfile -File tools\build.ps1

.EXAMPLE
    powershell -NoProfile -File tools\build.ps1 -Test

.EXAMPLE
    powershell -NoProfile -File tools\build.ps1 -Clean -Test
#>
param(
    [string]$Preset = 'local-msvc',
    [switch]$Test,
    [switch]$Clean
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $root 'build'

Push-Location $root
try {
    $needClean = $Clean.IsPresent -or -not (Test-Path (Join-Path $buildDir 'CMakeCache.txt'))

    if (-not $needClean) {
        $newestHeader = Get-ChildItem -Path (Join-Path $root 'src'), (Join-Path $root 'tests') `
            -Recurse -File -Include *.h, *.hpp -ErrorAction SilentlyContinue |
            Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
        $newestObject = Get-ChildItem -Path $buildDir -Recurse -File -Filter *.obj -ErrorAction SilentlyContinue |
            Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1

        if ($newestHeader -and (-not $newestObject -or
                $newestHeader.LastWriteTimeUtc -gt $newestObject.LastWriteTimeUtc)) {
            $needClean = $true
            Write-Host "header newer than objects ($($newestHeader.Name)); rebuilding from scratch"
        }
    }

    cmake --preset $Preset
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    if ($needClean) {
        cmake --build --preset $Preset --clean-first
    } else {
        cmake --build --preset $Preset
    }
    if ($LASTEXITCODE -ne 0) {
        Write-Host 'build failed; if it mentions "Access is denied" on laurel.exe, close the running app and retry' -ForegroundColor Yellow
        exit $LASTEXITCODE
    }

    if ($Test.IsPresent) {
        ctest --preset $Preset
        exit $LASTEXITCODE
    }
}
finally {
    Pop-Location
}
