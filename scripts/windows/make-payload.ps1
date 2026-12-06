# Collects what the Windows downloads are made from (make-msi.ps1, make-setup.ps1): spanly.exe from a
# Release build, version.txt, the docs, and the USB driver package with its catalog. The catalog
# comes from Inf2Cat (Windows Driver Kit), unsigned: CI signs it with the rest.
#
# Usage: scripts/windows/make-payload.ps1 -Build out\build\windows -Out payload
param(
  [Parameter(Mandatory)][string]$Build,
  [Parameter(Mandatory)][string]$Out
)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')

New-Item -ItemType Directory -Force -Path (Join-Path $Out 'driver') | Out-Null
Copy-Item (Join-Path $Build 'Release\spanly.exe'), (Join-Path $Build 'version.txt') $Out
Copy-Item (Join-Path $root 'README.md'), (Join-Path $root 'LICENSE') $Out
Copy-Item (Join-Path $root 'packaging\windows\driver\driver.ps1') (Join-Path $Out 'driver')

# Inf2Cat catalogs the driver package in a folder of its own (just the .inf).
$package = Join-Path ([IO.Path]::GetTempPath()) "spanly-driver-$PID"
New-Item -ItemType Directory -Force -Path $package | Out-Null
Copy-Item (Join-Path $root 'packaging\windows\driver\spanly-winusb.inf') $package
$inf2cat = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin" -Recurse -Filter Inf2Cat.exe |
  Where-Object { $_.Directory.Name -eq 'x86' } | Sort-Object FullName -Descending | Select-Object -First 1
if (-not $inf2cat) { throw 'Inf2Cat not found: it comes with the Windows Driver Kit' }
& $inf2cat.FullName "/driver:$package" '/os:10_X64'
if ($LASTEXITCODE -ne 0) { throw "Inf2Cat failed ($LASTEXITCODE)" }
Copy-Item (Join-Path $package 'spanly-winusb.inf'), (Join-Path $package 'spanly-winusb.cat') (Join-Path $Out 'driver')
Remove-Item -Recurse -Force $package
Get-ChildItem -Recurse $Out | ForEach-Object { $_.FullName }
