# Collects what the Windows downloads are made from (make-msi.ps1, make-setup.ps1): spanly.exe and
# libusb-1.0.dll (vcpkg copies it beside spanly.exe) from a
# Release build, version.txt, the docs, and the USB driver package with its catalog. The catalog
# comes from Inf2Cat (Windows Driver Kit), unsigned: CI signs it with the rest. Also driver\vdd\,
# the Virtual Display Driver for Extend mode: a release of it, as published (already signed), checked
# against the SHA-256 below; to move to a newer one, change $vddVersion and the hashes. -Arch arm64:
# the same for Windows on ARM (experimental), from an ARM64 build.
#
# Usage: scripts/windows/make-payload.ps1 -Build out\build\windows -Out payload
param(
  [Parameter(Mandatory)][string]$Build,
  [Parameter(Mandatory)][string]$Out,
  [ValidateSet('x64', 'arm64')][string]$Arch = 'x64'
)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')

New-Item -ItemType Directory -Force -Path (Join-Path $Out 'driver') | Out-Null
Copy-Item (Join-Path $Build 'Release\spanly.exe'), (Join-Path $Build 'Release\libusb-1.0.dll'), (Join-Path $Build 'version.txt') $Out
Copy-Item (Join-Path $root 'README.md'), (Join-Path $root 'LICENSE') $Out
Copy-Item (Join-Path $root 'packaging\windows\driver\driver.ps1') (Join-Path $Out 'driver')

# Inf2Cat catalogs the driver package in a folder of its own (just the .inf): one catalog for both
# kinds of PC (the .inf has a section for each; ARM64 from Windows 10 1709).
$package = Join-Path ([IO.Path]::GetTempPath()) "spanly-driver-$PID"
New-Item -ItemType Directory -Force -Path $package | Out-Null
Copy-Item (Join-Path $root 'packaging\windows\driver\spanly-winusb.inf') $package
$inf2cat = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin" -Recurse -Filter Inf2Cat.exe |
  Where-Object { $_.Directory.Name -eq 'x86' } | Sort-Object FullName -Descending | Select-Object -First 1
if (-not $inf2cat) { throw 'Inf2Cat not found: it comes with the Windows Driver Kit' }
& $inf2cat.FullName "/driver:$package" '/os:10_X64,10_RS3_ARM64'
if ($LASTEXITCODE -ne 0) { throw "Inf2Cat failed ($LASTEXITCODE)" }
Copy-Item (Join-Path $package 'spanly-winusb.inf'), (Join-Path $package 'spanly-winusb.cat') (Join-Path $Out 'driver')
Remove-Item -Recurse -Force $package

# The Virtual Display Driver (github.com/VirtualDrivers/Virtual-Display-Driver, MIT): its x64 or ARM64
# driver-only release, and its license.
$vddVersion = '26.12.3'
$vddZip = @{  # file name in the release, SHA-256
  'x64'   = @('VirtualDisplayDriver-x64.Driver.Only.zip', '9238068C6288E05445381E7BFB111D71E1A554D44F5F9293D5156D181C83C066')
  'arm64' = @('VirtualDisplayDriver-ARM64.Driver.Only.zip', '7CAB01391C58219FD37D04D01114A1F9B55241C321B3B0B074FFBAA3868C2274')
}[$Arch]
$vddLicenseHash = 'C2285C867DDC9B88F43B4F8FA2C77A9EEC66207166C1217B37353A2CCD62AC03'
$vddRepo = 'https://github.com/VirtualDrivers/Virtual-Display-Driver'
$vdd = Join-Path $Out 'driver\vdd'
$download = Join-Path ([IO.Path]::GetTempPath()) "spanly-vdd-$PID"
New-Item -ItemType Directory -Force -Path $vdd, $download | Out-Null
try {
  $zip = Join-Path $download 'vdd.zip'
  $license = Join-Path $download 'LICENSE'
  $ProgressPreference = 'SilentlyContinue' # much faster downloads in Windows PowerShell
  Invoke-WebRequest -UseBasicParsing -OutFile $zip "$vddRepo/releases/download/$vddVersion/$($vddZip[0])"
  Invoke-WebRequest -UseBasicParsing -OutFile $license "https://raw.githubusercontent.com/VirtualDrivers/Virtual-Display-Driver/$vddVersion/LICENSE"
  foreach ($check in @(@($zip, $vddZip[1]), @($license, $vddLicenseHash))) {
    $sha = [Security.Cryptography.SHA256]::Create()
    $actual = -join ($sha.ComputeHash([IO.File]::ReadAllBytes($check[0])) | ForEach-Object { $_.ToString('X2') })
    $sha.Dispose()
    if ($actual -ne $check[1]) { throw "Virtual Display Driver ${vddVersion}: $($check[0]) has SHA-256 $actual, not $($check[1])" }
  }
  Expand-Archive -Path $zip -DestinationPath (Join-Path $download 'x')
  foreach ($name in 'MttVDD.inf', 'MttVDD.dll', 'MttVDD.cat', 'vdd_settings.xml') {
    Copy-Item (Join-Path $download "x\$name") $vdd
  }
  Copy-Item $license $vdd
} finally {
  Remove-Item -Recurse -Force $download -ErrorAction SilentlyContinue
}
Get-ChildItem -Recurse $Out | ForEach-Object { $_.FullName }
