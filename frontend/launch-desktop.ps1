$ErrorActionPreference = "Stop"
$FrontendDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$RootDir = Split-Path -Parent $FrontendDir

# Locate Node.js even if CLion starts with a minimal PATH
$NodeExe = (Get-Command node -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty Source)
if (-not $NodeExe -and (Test-Path "C:\Program Files\nodejs\node.exe")) {
    $NodeExe = "C:\Program Files\nodejs\node.exe"
}
if (-not $NodeExe) {
    Write-Error "Node.js not found. Install Node.js LTS or add it to PATH."
    exit 1
}

# Pick the most recently built budget_optimizer.exe (Debug or Release, root or backend)
$Candidates = @(
    (Join-Path $RootDir "cmake-build-debug\backend\budget_optimizer.exe"),
    (Join-Path $RootDir "cmake-build-release\backend\budget_optimizer.exe"),
    (Join-Path $RootDir "backend\cmake-build-debug\budget_optimizer.exe"),
    (Join-Path $RootDir "backend\cmake-build-release\budget_optimizer.exe")
) | Where-Object { Test-Path $_ } | Sort-Object { (Get-Item $_).LastWriteTimeUtc } -Descending

if ($Candidates.Count -gt 0) {
    $env:BUDGET_OPTIMIZER_BIN = $Candidates[0]
}

Set-Location $FrontendDir
& $NodeExe (Join-Path $FrontendDir "launch-desktop.mjs")
exit $LASTEXITCODE
