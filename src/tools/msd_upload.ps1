# Upload a compiled image to the OpenSDA mass-storage drive.
#
# Supported interfaces:
#   * mbed / DAPLink MSD  (drive contains MBED.HTM)  -> copy .bin
#   * P&E MSD debug app   (drive contains FSL_WEB.HTM) -> copy .s19
#   * P&E BOOTLOADER only (no application installed)  -> error
param(
    [Parameter(Mandatory=$true)][string]$Elf,
    [Parameter(Mandatory=$true)][string]$Bin,
    [Parameter(Mandatory=$true)][string]$Objcopy
)

$ErrorActionPreference = 'Stop'

function Get-CandidateDrives {
    Get-Volume | Where-Object { $_.DriveType -eq 'Removable' -and $_.DriveLetter } | ForEach-Object {
        $root = "$($_.DriveLetter):\"
        [pscustomobject]@{ Letter = $_.DriveLetter; Root = $root; Label = $_.FileSystemLabel }
    }
}

function Find-Interface {
    foreach ($d in Get-CandidateDrives) {
        if (Test-Path (Join-Path $d.Root 'MBED.HTM'))        { return @{ Drive = $d; Kind = 'mbed' } }
        if (Test-Path (Join-Path $d.Root 'DETAILS.TXT'))     { return @{ Drive = $d; Kind = 'mbed' } }
        if (Test-Path (Join-Path $d.Root 'FSL_WEB.HTM'))     { return @{ Drive = $d; Kind = 'pe'   } }
        if ($d.Label -eq 'MBED')                             { return @{ Drive = $d; Kind = 'mbed' } }
    }
    return $null
}

$iface = Find-Interface
if (-not $iface) {
    $drives = (Get-CandidateDrives | ForEach-Object { "$($_.Letter): ($($_.Label))" }) -join ', '
    throw "No OpenSDA mass-storage drive found. Removable drives: $drives. Put the board in MSD/application mode (not BOOTLOADER) and retry."
}

$drive = $iface.Drive
$name  = [IO.Path]::GetFileNameWithoutExtension($Elf)

if ($drive.Label -eq 'BOOTLOADER' -and -not (Test-Path (Join-Path $drive.Root 'MBED.HTM')) -and -not (Test-Path (Join-Path $drive.Root 'FSL_WEB.HTM'))) {
    throw "The board is in BOOTLOADER mode (no OpenSDA application installed). Install the interface firmware first."
}

if ($iface.Kind -eq 'mbed') {
    $target = Join-Path $drive.Root "$name.bin"
    Write-Host "Uploading $target (mbed MSD)..."
    Copy-Item -LiteralPath $Bin -Destination $target -Force
}
else {
    # P&E MSD application: accepts S-records.
    $s19 = [IO.Path]::ChangeExtension($Bin, '.s19')
    Write-Host "Converting to S-record..."
    & $Objcopy -O srec $Elf $s19
    if ($LASTEXITCODE -ne 0) { throw "objcopy failed to create $s19" }
    $target = Join-Path $drive.Root "$name.s19"
    Write-Host "Uploading $target (P&E MSD)..."
    Copy-Item -LiteralPath $s19 -Destination $target -Force
}

Start-Sleep -Milliseconds 1500
Write-Host "Upload complete."
