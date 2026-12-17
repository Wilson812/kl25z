# build_release.ps1 - build the KL25Z Arduino platform archive and the
# Boards Manager index file.
#
#   .\build_release.ps1 -Version 1.0.0 -RepoUrl https://github.com/USER/REPO
#
# It stages the platform from the locally installed copy, makes the toolchain
# path relocatable, zips it as dist/kl25z-<version>.zip, then writes
# package_kl25z_index.json with the correct SHA-256 and size.

param(
    [string]$Version    = '1.0.0',
    [string]$RepoUrl    = 'https://github.com/USERNAME/arduino-kl25z',
    [string]$Maintainer = 'Your Name',
    [string]$Email      = 'you@example.com',
    [string]$Source     = (Join-Path $PSScriptRoot 'src')
)

$ErrorActionPreference = 'Stop'
$root  = $PSScriptRoot
$dist  = Join-Path $root 'dist'
$stage = Join-Path $dist 'kl25z'
$zip   = Join-Path $dist "kl25z-$Version.zip"
$index = Join-Path $root 'package_kl25z_index.json'

if (-not (Test-Path -LiteralPath (Join-Path $Source 'platform.txt'))) {
    throw "Source platform not found at '$Source'. Pass -Source <path to the platform files (platform.txt, boards.txt, cores, variants, system, tools)>."
}

# ---------------------------------------------------------------- stage -----
if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
New-Item -ItemType Directory -Path $stage -Force | Out-Null

# The Wi-Fi helper library (WicedSpi) targets a module that cannot work on the
# KL25Z, so it is not shipped.
foreach ($item in 'platform.txt', 'boards.txt', 'cores', 'variants', 'system', 'tools') {
    $src = Join-Path $Source $item
    if (-not (Test-Path -LiteralPath $src)) { throw "Missing '$item' in $Source" }
    Copy-Item -LiteralPath $src -Destination $stage -Recurse -Force
}

# ------------------------------------------------- make it relocatable -----
$platformPath = Join-Path $stage 'platform.txt'
$text = Get-Content -LiteralPath $platformPath -Raw

function Replace-Or-Throw {
    param([string]$Text, [string]$Pattern, [string]$Replacement, [string]$What)
    if (-not [regex]::IsMatch($Text, $Pattern)) {
        throw "Could not patch $What (pattern '$Pattern' not found)."
    }
    return [regex]::Replace($Text, $Pattern, $Replacement)
}

# Toolchain comes from the official Arduino index as a tool dependency.
$text = Replace-Or-Throw $text '(?m)^compiler\.path=.*$' `
    'compiler.path={runtime.tools.arm-none-eabi-gcc.path}/bin/' 'compiler.path'

# gnu++17 is not understood by the 7.2.1 toolchain that Boards Manager installs.
$text = Replace-Or-Throw $text '-std=gnu\+\+17' '-std=gnu++11' 'the C++ standard flag'

# Forward slashes work on Windows and on Linux/macOS; backslashes do not.
$text = Replace-Or-Throw $text '\\system\\device' '/system/device' 'the system/device include path'
$text = Replace-Or-Throw $text '\\system\\cmsis'  '/system/cmsis'  'the system/cmsis include path'
$text = Replace-Or-Throw $text '\{build\.core\.path\}\\kl25z\.ld' '{build.core.path}/kl25z.ld' 'the linker script path'

$text = Replace-Or-Throw $text '(?m)^version=.*$' "version=$Version" 'the platform version'

Set-Content -LiteralPath $platformPath -Value $text -NoNewline -Encoding ascii

# ---------------------------------------------------------------- zip ------
New-Item -ItemType Directory -Path $dist -Force | Out-Null
if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
Compress-Archive -Path $stage -DestinationPath $zip -CompressionLevel Optimal
Remove-Item -LiteralPath $stage -Recurse -Force

$hash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLower()
$size = (Get-Item -LiteralPath $zip).Length
$url  = "$($RepoUrl.TrimEnd('/'))/releases/download/v$Version/kl25z-$Version.zip"

# --------------------------------------------------------------- index -----
$json = @"
{
  "packages": [
    {
      "name": "kl25z",
      "maintainer": "$Maintainer",
      "websiteURL": "$RepoUrl",
      "email": "$Email",
      "help": {
        "online": "$RepoUrl/blob/main/README.md"
      },
      "platforms": [
        {
          "name": "KL25Z Boards (FRDM-KL25Z + Avnet Wi-Go)",
          "architecture": "kl25z",
          "version": "$Version",
          "category": "Contributed",
          "url": "$url",
          "archiveFileName": "kl25z-$Version.zip",
          "checksum": "SHA-256:$hash",
          "size": "$size",
          "boards": [
            { "name": "FRDM-KL25Z (Wi-Go)" }
          ],
          "toolsDependencies": [
            {
              "packager": "arduino",
              "name": "arm-none-eabi-gcc",
              "version": "7-2017q4"
            }
          ]
        }
      ],
      "tools": []
    }
  ]
}
"@
# UTF-8 without BOM: Arduino IDE and arduino-cli parse these files directly.
[System.IO.File]::WriteAllText($index, $json, [System.Text.UTF8Encoding]::new($false))

# Fail early if the generated index is not valid JSON.
$null = Get-Content -LiteralPath $index -Raw | ConvertFrom-Json

Write-Host ''
Write-Host "archive : $zip"
Write-Host "size    : $size"
Write-Host "sha256  : $hash"
Write-Host "url     : $url"
Write-Host "index   : $index"
Write-Host ''
Write-Host 'Next: upload the zip as a GitHub release asset, commit the index,'
Write-Host 'then add the index raw URL in Arduino IDE -> Additional Boards Manager URLs.'
