# Builds Spanly's Windows Installer package (.msi) from scratch with what Windows has built in: the
# tables are in packaging\windows\msi (Windows Installer's .idt text format, with @NAME@ placeholders
# filled in here), makecab packs the files into the cabinet, and Windows Installer's own scripting
# interface (WindowsInstaller.Installer) puts the package together. No WiX or other tools.
#
# What the package installs, for all users (64-bit Windows 10 or 11): Program Files\Spanly\spanly.exe,
# libusb-1.0.dll, README.md, LICENSE and a Start menu shortcut; and Program Files\Spanly\driver\:
# the USB driver package (Microsoft's WinUSB for tablets in USB accessory mode) and, in vdd\, the
# Virtual Display Driver for Extend mode. driver.ps1 adds both to Windows after the files are copied
# (signing the USB one on the PC if the build isn't signed) and removes them before they go. A newer
# version replaces an older one (same UpgradeCode); an older one doesn't install over a newer one.
# The MSI shows only a progress bar (LIMITUI); the setup program (make-setup.ps1) adds the pages.
#
# Usage: scripts\windows\make-msi.ps1 -Payload payload -Out out\package\spanly-windows-x86_64.msi [-Arch arm64]
#   payload: from make-payload.ps1 (spanly.exe, libusb-1.0.dll, version.txt, README.md, LICENSE,
#   driver\ with driver\vdd\)
#   -Arch arm64: for a payload made with -Arch arm64 (Windows on ARM, experimental); the package is
#   marked for ARM64 PCs.
param(
  [Parameter(Mandatory)][string]$Payload,
  [Parameter(Mandatory)][string]$Out,
  [ValidateSet('x64', 'arm64')][string]$Arch = 'x64'
)
$ErrorActionPreference = 'Stop'
$templates = Join-Path $PSScriptRoot '..\..\packaging\windows\msi'

# The files by their File table key, which is also their name in the cabinet, in the table's order.
$files = [ordered]@{
  'spanly.exe'        = 'spanly.exe'
  'README.md'         = 'README.md'
  'LICENSE'           = 'LICENSE'
  'driver.ps1'        = 'driver\driver.ps1'
  'spanly_winusb.inf' = 'driver\spanly-winusb.inf'
  'spanly_winusb.cat' = 'driver\spanly-winusb.cat'
  'libusb_1.0.dll'    = 'libusb-1.0.dll'
  'vdd_MttVDD.inf'    = 'driver\vdd\MttVDD.inf'
  'vdd_MttVDD.dll'    = 'driver\vdd\MttVDD.dll'
  'vdd_MttVDD.cat'    = 'driver\vdd\MttVDD.cat'
  'vdd_settings.xml'  = 'driver\vdd\vdd_settings.xml'
  'vdd_LICENSE'       = 'driver\vdd\LICENSE'
}

# Windows Installer versions are numbers only: 1.2.3-4-gabc1234 -> 1.2.3.
$described = (Get-Content -Raw (Join-Path $Payload 'version.txt')).Trim()
if ($described -notmatch '^v?(\d+)\.(\d+)\.(\d+)') { throw "No version in '$described'" }
if ([int]$Matches[1] -gt 255 -or [int]$Matches[2] -gt 255 -or [int]$Matches[3] -gt 65535) {
  throw "$described is beyond what Windows Installer allows (255.255.65535)"
}
$version = '{0}.{1}.{2}' -f $Matches[1], $Matches[2], $Matches[3]

$values = @{
  'VERSION'      = $version
  'PLATFORM'     = @{ 'x64' = 'x64'; 'arm64' = 'Arm64' }[$Arch]  # the summary's Template
  'PRODUCT_CODE' = '{' + [guid]::NewGuid().ToString().ToUpper() + '}'  # new for every build
  'PACKAGE_CODE' = '{' + [guid]::NewGuid().ToString().ToUpper() + '}'
}
foreach ($key in $files.Keys) {
  $values["SIZE:$key"] = (Get-Item (Join-Path $Payload $files[$key])).Length
}

$work = Join-Path ([IO.Path]::GetTempPath()) ('spanly-msi-' + [guid]::NewGuid())
$tables = (New-Item -ItemType Directory -Path (Join-Path $work 'tables')).FullName
try {
  foreach ($template in Get-ChildItem -Path $templates -Filter '*.idt') {
    $text = [regex]::Replace([IO.File]::ReadAllText($template.FullName), '@([A-Z_]+(:[\w.]+)?)@', {
        param($match)
        $name = $match.Groups[1].Value
        if (-not $values.ContainsKey($name)) { throw "$($template.Name): unknown placeholder @$name@" }
        [string]$values[$name]
      })
    # The text archive format: tab-separated columns, lines ending in CR LF.
    [IO.File]::WriteAllText((Join-Path $tables $template.Name), ($text -replace "`r?`n", "`r`n"),
      [Text.Encoding]::ASCII)
  }

  # makecab (built into Windows) packs the files into one cabinet, named by their File keys.
  $ddf = @(
    '.OPTION EXPLICIT'
    '.Set CabinetNameTemplate=spanly.cab'
    ".Set DiskDirectoryTemplate=""$work"""
    ".Set RptFileName=""$work\spanly.rpt"""
    ".Set InfFileName=""$work\spanly.inf"""
    '.Set Cabinet=on'
    '.Set Compress=on'
    '.Set CompressionType=LZX'
    '.Set CompressionMemory=21'
    '.Set MaxDiskSize=0'
  ) + @($files.Keys | ForEach-Object { '"{0}" "{1}"' -f (Resolve-Path (Join-Path $Payload $files[$_])), $_ })
  Set-Content -Path "$work\spanly.ddf" -Value $ddf -Encoding ASCII
  $log = & makecab.exe /F "$work\spanly.ddf" 2>&1
  if ($LASTEXITCODE -ne 0) { throw "makecab failed ($LASTEXITCODE): $log" }

  # The scripting interface is late-bound COM: its methods are called by name.
  function Invoke-Msi($Object, [string]$Name, [object[]]$Arguments = @(), $Kind = 'InvokeMethod') {
    $Object.GetType().InvokeMember($Name, [Reflection.BindingFlags]$Kind, $null, $Object, $Arguments)
  }
  $out = [IO.Path]::GetFullPath($Out)
  New-Item -ItemType Directory -Force -Path (Split-Path $out) | Out-Null
  Remove-Item -Path $out -ErrorAction SilentlyContinue
  $installer = New-Object -ComObject WindowsInstaller.Installer
  $database = Invoke-Msi $installer 'OpenDatabase' @($out, 3)  # msiOpenDatabaseModeCreate
  foreach ($table in Get-ChildItem -Path $tables -Filter '*.idt') {
    Invoke-Msi $database 'Import' @($tables, $table.Name)  # _SummaryInformation.idt too
  }
  # The cabinet becomes a stream of the package: the Media table names it #spanly.cab.
  $view = Invoke-Msi $database 'OpenView' @('SELECT `Name`, `Data` FROM `_Streams`')
  Invoke-Msi $view 'Execute'
  $record = Invoke-Msi $installer 'CreateRecord' @(2)
  Invoke-Msi $record 'StringData' @(1, 'spanly.cab') 'SetProperty'
  Invoke-Msi $record 'SetStream' @(2, "$work\spanly.cab")
  Invoke-Msi $view 'Modify' @(1, $record)  # msiViewModifyInsert
  Invoke-Msi $view 'Close'
  Invoke-Msi $database 'Commit'
  # Let go of the file before anything else (signing) opens it.
  foreach ($object in $record, $view, $database, $installer) {
    [void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($object)
  }
  Write-Output "make-msi: $out (Spanly $version)"
} finally {
  Remove-Item -Recurse -Force -Path $work -ErrorAction SilentlyContinue
}
