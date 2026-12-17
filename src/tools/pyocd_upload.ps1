# Upload a compiled image to the KL25Z through the OpenSDA (DAPLink) probe using
# pyOCD over SWD.  This replaces the old mass-storage copy flow and works with
# the DAPLink v0257 interface firmware now flashed on the K20.
#
#   python -m pyocd flash -t kl25z -M under-reset -e chip --base-address 0 image.bin
#
param(
    [Parameter(Mandatory=$true)][string]$Bin
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path -LiteralPath $Bin)) {
    throw "Image not found: $Bin"
}

# Locate a Python that can import pyocd.
$candidates = @()
foreach ($name in 'python', 'python3', 'py') {
    $cmd = Get-Command $name -ErrorAction SilentlyContinue
    if ($cmd) { $candidates += $cmd.Source }
}
$candidates += (Join-Path $env:LOCALAPPDATA 'Programs\Python\Python314\python.exe')
$candidates += (Join-Path $env:LOCALAPPDATA 'Programs\Python\Python313\python.exe')
$candidates += (Join-Path $env:LOCALAPPDATA 'Programs\Python\Python312\python.exe')
$candidates += (Join-Path $env:LOCALAPPDATA 'Programs\Python\Python311\python.exe')

$py = $null
foreach ($c in $candidates) {
    if ($c -and (Test-Path -LiteralPath $c)) {
        & $c -c "import pyocd" 2>$null
        if ($LASTEXITCODE -eq 0) { $py = $c; break }
    }
}
if (-not $py) {
    throw "Could not find a Python interpreter with the 'pyocd' module installed. Run: python -m pip install pyocd"
}

Write-Host "Flashing $Bin via pyOCD (DAPLink/SWD)..."
& $py -m pyocd flash -t kl25z -M under-reset -e chip --base-address 0 $Bin
if ($LASTEXITCODE -ne 0) {
    throw "pyOCD flash failed (exit $LASTEXITCODE). Is the board connected and running DAPLink firmware?"
}
Write-Host "Upload complete."
