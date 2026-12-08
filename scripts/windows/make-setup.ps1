# Makes the setup program around the MSI (NSIS: packaging\windows\setup.nsi) and the ZIP with just
# the program, to run without installing. NSIS comes with GitHub's Windows images; elsewhere install
# it (https://nsis.sourceforge.io) or put makensis on PATH.
#
# Usage: scripts\windows\make-setup.ps1 -Payload payload -Msi out\package\spanly-windows-x86_64.msi -OutDir out\package
param(
  [Parameter(Mandatory)][string]$Payload,
  [Parameter(Mandatory)][string]$Msi,
  [Parameter(Mandatory)][string]$OutDir
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$out = (New-Item -ItemType Directory -Force -Path $OutDir).FullName

$described = (Get-Content -Raw (Join-Path $Payload 'version.txt')).Trim()
if ($described -notmatch '^v?(\d+\.\d+\.\d+)') { throw "No version in '$described'" }
$version = $Matches[1]

$makensis = (Get-Command makensis -ErrorAction SilentlyContinue).Source
if (-not $makensis) { $makensis = "${env:ProgramFiles(x86)}\NSIS\makensis.exe" }
if (-not (Test-Path $makensis)) { throw 'makensis (NSIS) not found' }
& $makensis /V2 "/DVERSION=$version" "/DMSI=$((Resolve-Path $Msi).Path)" "/DLICENSE=$root\LICENSE" `
  "/DOUTFILE=$out\spanly-windows-x86_64-setup.exe" "$root\packaging\windows\setup.nsi"
if ($LASTEXITCODE -ne 0) { throw "makensis failed ($LASTEXITCODE)" }

$work = Join-Path ([IO.Path]::GetTempPath()) ('spanly-zip-' + [guid]::NewGuid())
$folder = New-Item -ItemType Directory -Path (Join-Path $work 'spanly-windows-x86_64')
try {
  Copy-Item (Join-Path $Payload 'spanly.exe'), (Join-Path $Payload 'libusb-1.0.dll'), (Join-Path $Payload 'README.md'), (Join-Path $Payload 'LICENSE') $folder
  Compress-Archive -Path $folder.FullName -DestinationPath "$out\spanly-windows-x86_64.zip" -Force
} finally {
  Remove-Item -Recurse -Force -Path $work -ErrorAction SilentlyContinue
}
Get-ChildItem -Path $out -Filter 'spanly-windows-*' | ForEach-Object { '{0}  {1:N0} bytes' -f $_.Name, $_.Length }
