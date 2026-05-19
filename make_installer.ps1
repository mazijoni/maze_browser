# make_installer.ps1 — Run from Windows PowerShell or by double-clicking.
# Launches the build + installer script inside MSYS2 MinGW64.
#
# Usage:
#   .\make_installer.ps1           # uses version from setup.nsi
#   .\make_installer.ps1 0.2.0     # overrides version

param(
    [string]$Version = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = $PSScriptRoot
$bash     = "C:\msys64\usr\bin\bash.exe"
$script   = "$repoRoot\make_installer.sh"

if (-not (Test-Path $bash)) {
    Write-Error "MSYS2 not found at C:\msys64. Install from https://www.msys2.org"
    exit 1
}

if (-not (Test-Path $script)) {
    Write-Error "make_installer.sh not found next to this script."
    exit 1
}

# Convert Windows path to MSYS2 path (C:\foo -> /c/foo, G:\My Drive\... -> /g/My Drive/...)
function ToMsysPath($winPath) {
    $p = $winPath -replace '\\', '/'
    if ($p -match '^([A-Za-z]):(.*)') {
        return '/' + $Matches[1].ToLower() + $Matches[2]
    }
    return $p
}

$msysScript = ToMsysPath $script
$args_str   = if ($Version) { " '$Version'" } else { "" }

Write-Host "Starting Orbit Browser build..." -ForegroundColor Cyan
Write-Host "Script: $msysScript"
Write-Host ""

& $bash --login -c "cd '$(ToMsysPath $repoRoot)' && bash '$msysScript'$args_str"

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "Build failed (exit code $LASTEXITCODE)." -ForegroundColor Red
    exit $LASTEXITCODE
}
