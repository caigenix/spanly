# Makes the setup program around the MSI (NSIS: packaging\windows\setup.nsi) and the ZIP with just
# the program, to run without installing. NSIS comes with GitHub's Windows images; elsewhere install
# it (https://nsis.sourceforge.io) or put makensis on PATH. -Arch arm64: the Windows on ARM ones
# (experimental), named spanly-windows-arm64-*.
#
# Usage: scripts\windows\make-setup.ps1 -Payload payload -Msi out\package\spanly-windows-x86_64.msi -OutDir out\package [-Arch arm64]
param(
  [Parameter(Mandatory)][string]$Payload,
  [Parameter(Mandatory)][string]$Msi,
  [Parameter(Mandatory)][string]$OutDir,
  [ValidateSet('x64', 'arm64')][string]$Arch = 'x64'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$out = (New-Item -ItemType Directory -Force -Path $OutDir).FullName
$name = @{ 'x64' = 'spanly-windows-x86_64'; 'arm64' = 'spanly-windows-arm64' }[$Arch]

$described = (Get-Content -Raw (Join-Path $Payload 'version.txt')).Trim()
if ($described -notmatch '^v?(\d+\.\d+\.\d+)') { throw "No version in '$described'" }
$version = $Matches[1]

$makensis = (Get-Command makensis -ErrorAction SilentlyContinue).Source
if (-not $makensis) { $makensis = "${env:ProgramFiles(x86)}\NSIS\makensis.exe" }
if (-not (Test-Path $makensis)) { throw 'makensis (NSIS) not found' }
$defines = @("/DVERSION=$version", "/DMSI=$((Resolve-Path $Msi).Path)", "/DLICENSE=$root\LICENSE", "/DOUTFILE=$out\$name-setup.exe")
if ($Arch -eq 'arm64') { $defines += '/DARM64' }
& $makensis /V2 @defines "$root\packaging\windows\setup.nsi"
if ($LASTEXITCODE -ne 0) { throw "makensis failed ($LASTEXITCODE)" }

$work = Join-Path ([IO.Path]::GetTempPath()) ('spanly-zip-' + [guid]::NewGuid())
$folder = New-Item -ItemType Directory -Path (Join-Path $work $name)
try {
  Copy-Item (Join-Path $Payload 'spanly.exe'), (Join-Path $Payload 'libusb-1.0.dll'), (Join-Path $Payload 'README.md'), (Join-Path $Payload 'LICENSE') $folder
  Compress-Archive -Path $folder.FullName -DestinationPath "$out\$name.zip" -Force
} finally {
  Remove-Item -Recurse -Force -Path $work -ErrorAction SilentlyContinue
}
Get-ChildItem -Path $out -Filter "$name*" | ForEach-Object { '{0}  {1:N0} bytes' -f $_.Name, $_.Length }
