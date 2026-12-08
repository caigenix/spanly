# Adds or removes Spanly's drivers. The Spanly installer (MSI) runs it as the local system account:
#   driver.ps1 install    after the files are in place (also on repair)
#   driver.ps1 uninstall  before they are removed (also when upgrading)
#
# 1. The USB driver package (spanly-winusb.inf: Microsoft's WinUSB for Android tablets in USB
#    accessory mode). Windows installs a driver package only from a signed catalog, by a publisher
#    it trusts. A release signed in CI brings its own signature, and this trusts that certificate.
#    Otherwise it does what Zadig does: a certificate made here, on this PC, signs the catalog,
#    Windows is told to trust it, and its private key is deleted at once, so it can never sign
#    anything else. Uninstalling removes the driver and the certificate.
# 2. The Virtual Display Driver (vdd\, github.com/VirtualDrivers/Virtual-Display-Driver, MIT,
#    signed by the SignPath Foundation): the monitor Extend mode shows the tablet as. Its device
#    (Root\MttVDD) is made here, its settings live in %ProgramData%\Spanly\VirtualDisplayDriver,
#    where Spanly adds the tablet's resolution, and Spanly attaches its monitor to the desktop only
#    while a tablet extends it (src/platform/windows/display.cpp). If the driver was installed
#    before Spanly (on its own), it is left as it is. Uninstalling removes only what this added.
#
# What it did goes to %windir%\Temp\spanly-driver.log.
param(
  [Parameter(Mandatory)][ValidateSet('install', 'uninstall')][string]$Action
)
$ErrorActionPreference = 'Stop'
Start-Transcript -Path (Join-Path $env:windir 'Temp\spanly-driver.log') -Append | Out-Null

$key = 'HKLM:\SOFTWARE\Spanly'
$pnputil = Join-Path $env:windir 'System32\pnputil.exe'

function Open-Store([string]$Name) {
  $store = [Security.Cryptography.X509Certificates.X509Store]::new($Name, 'LocalMachine')
  $store.Open('ReadWrite')
  return $store
}

function Remove-SpanlyDriver {
  # Every copy of the package in the driver store (pnputil gave each an oem<N>.inf name).
  Get-WindowsDriver -Online |
    Where-Object { [IO.Path]::GetFileName($_.OriginalFileName) -eq 'spanly-winusb.inf' } |
    ForEach-Object { & $pnputil /delete-driver $_.Driver /uninstall /force }
}

# The certificate this script told Windows to trust is recorded, so that it can go again.
function Add-SpanlyCertificate($Certificate, [string[]]$Stores) {
  $public = [Security.Cryptography.X509Certificates.X509Certificate2]::new($Certificate.RawData)
  foreach ($name in $Stores) {
    $store = Open-Store $name
    $store.Add($public)
    $store.Close()
  }
  New-Item -Path $key -Force | Out-Null
  Set-ItemProperty -Path $key -Name DriverCertificate -Value $public.Thumbprint
}

function Remove-SpanlyCertificate {
  $thumbprint = (Get-ItemProperty -Path $key -ErrorAction SilentlyContinue).DriverCertificate
  if ($thumbprint) {
    foreach ($name in 'Root', 'TrustedPublisher') {
      $store = Open-Store $name
      $store.Certificates.Find('FindByThumbprint', $thumbprint, $false) | ForEach-Object { $store.Remove($_) }
      $store.Close()
    }
  }
  Remove-ItemProperty -Path $key -Name DriverCertificate -ErrorAction SilentlyContinue
}

# --- The Virtual Display Driver ---

$vddHardwareId = 'Root\MttVDD'
$vddKey = 'HKLM:\SOFTWARE\MikeTheTech\VirtualDisplayDriver' # where the driver looks for VDDPATH
$vddConfig = Join-Path $env:ProgramData 'Spanly\VirtualDisplayDriver'

# Makes a root-enumerated device for the driver (what `devcon install` does), with SetupAPI.
function New-RootDevice([string]$HardwareId) {
  Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class SpanlyRootDevice {
  [StructLayout(LayoutKind.Sequential)] struct DevInfo { public int cbSize; public Guid ClassGuid; public int DevInst; public IntPtr Reserved; }
  [DllImport("setupapi.dll", SetLastError = true)] static extern IntPtr SetupDiCreateDeviceInfoList(ref Guid cls, IntPtr parent);
  [DllImport("setupapi.dll", SetLastError = true, CharSet = CharSet.Unicode)] static extern bool SetupDiCreateDeviceInfoW(IntPtr set, string name, ref Guid cls, string desc, IntPtr parent, int flags, ref DevInfo data);
  [DllImport("setupapi.dll", SetLastError = true)] static extern bool SetupDiSetDeviceRegistryPropertyW(IntPtr set, ref DevInfo data, int prop, byte[] value, int size);
  [DllImport("setupapi.dll", SetLastError = true)] static extern bool SetupDiCallClassInstaller(int fn, IntPtr set, ref DevInfo data);
  [DllImport("setupapi.dll", SetLastError = true)] static extern bool SetupDiDestroyDeviceInfoList(IntPtr set);
  public static void Create(string hardwareId) {
    Guid display = new Guid("4d36e968-e325-11ce-bfc1-08002be10318"); // the Display class
    IntPtr set = SetupDiCreateDeviceInfoList(ref display, IntPtr.Zero);
    if (set == new IntPtr(-1)) throw new System.ComponentModel.Win32Exception();
    try {
      DevInfo data = new DevInfo(); data.cbSize = Marshal.SizeOf(data);
      if (!SetupDiCreateDeviceInfoW(set, "Display", ref display, null, IntPtr.Zero, 1 /* DICD_GENERATE_ID */, ref data))
        throw new System.ComponentModel.Win32Exception();
      byte[] ids = System.Text.Encoding.Unicode.GetBytes(hardwareId + "\0\0"); // REG_MULTI_SZ
      if (!SetupDiSetDeviceRegistryPropertyW(set, ref data, 1 /* SPDRP_HARDWAREID */, ids, ids.Length))
        throw new System.ComponentModel.Win32Exception();
      if (!SetupDiCallClassInstaller(0x19 /* DIF_REGISTERDEVICE */, set, ref data))
        throw new System.ComponentModel.Win32Exception();
    } finally { SetupDiDestroyDeviceInfoList(set); }
  }
}
'@
  [SpanlyRootDevice]::Create($HardwareId)
}

function Get-VddDevices {
  Get-PnpDevice -ErrorAction SilentlyContinue | Where-Object { $_.HardwareID -contains $vddHardwareId }
}

function Install-Vdd {
  $state = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
  if (-not $state.VddInstalled -and (Get-VddDevices)) {
    Write-Output 'Virtual Display Driver: installed before Spanly, left as it is.'
    return
  }
  $inf = Join-Path $PSScriptRoot 'vdd\MttVDD.inf'
  if (-not (Test-Path $inf)) { Write-Output 'Virtual Display Driver: not in this package.'; return }
  New-Item -Path $key -Force | Out-Null

  # Its settings: Spanly (the user) adds the tablet's resolutions, the driver (Local Service)
  # rewrites the file when told to.
  New-Item -ItemType Directory -Force -Path $vddConfig | Out-Null
  $settings = Join-Path $vddConfig 'vdd_settings.xml'
  if (-not (Test-Path $settings)) { Copy-Item (Join-Path $PSScriptRoot 'vdd\vdd_settings.xml') $settings }
  $acl = Get-Acl $vddConfig
  foreach ($sid in 'S-1-5-32-545', 'S-1-5-19') { # Users, Local Service
    $who = [Security.Principal.SecurityIdentifier]::new($sid)
    $acl.AddAccessRule([Security.AccessControl.FileSystemAccessRule]::new($who, 'Modify',
        'ContainerInherit, ObjectInherit', 'None', 'Allow'))
  }
  Set-Acl -Path $vddConfig -AclObject $acl
  New-Item -Path $vddKey -Force | Out-Null
  Set-ItemProperty -Path $vddKey -Name VDDPATH -Value $vddConfig

  # Its publisher (the SignPath Foundation) trusted for driver packages, as pnputil can't ask.
  $signer = (Get-AuthenticodeSignature -FilePath (Join-Path $PSScriptRoot 'vdd\MttVDD.cat')).SignerCertificate
  if (-not $signer) { throw 'Virtual Display Driver: its catalog is not signed' }
  $store = Open-Store 'TrustedPublisher'
  if ($store.Certificates.Find('FindByThumbprint', $signer.Thumbprint, $false).Count -eq 0) {
    $store.Add([Security.Cryptography.X509Certificates.X509Certificate2]::new($signer.RawData))
    Set-ItemProperty -Path $key -Name VddCertificate -Value $signer.Thumbprint
  }
  $store.Close()

  if (-not (Get-VddDevices)) { New-RootDevice $vddHardwareId }
  Set-ItemProperty -Path $key -Name VddInstalled -Value 1
  & $pnputil /add-driver $inf /install
  if ($LASTEXITCODE -notin 0, 3010) { throw "Virtual Display Driver: pnputil failed ($LASTEXITCODE)" }
  Write-Output "Virtual Display Driver installed (pnputil $LASTEXITCODE)."
}

function Remove-Vdd {
  $state = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
  if (-not $state.VddInstalled) { return }
  Get-VddDevices | ForEach-Object { & $pnputil /remove-device $_.InstanceId }
  Get-WindowsDriver -Online |
    Where-Object { [IO.Path]::GetFileName($_.OriginalFileName) -eq 'mttvdd.inf' } |
    ForEach-Object { & $pnputil /delete-driver $_.Driver /uninstall /force }
  if ($state.VddCertificate) {
    $store = Open-Store 'TrustedPublisher'
    $store.Certificates.Find('FindByThumbprint', $state.VddCertificate, $false) | ForEach-Object { $store.Remove($_) }
    $store.Close()
  }
  if ((Get-ItemProperty -Path $vddKey -ErrorAction SilentlyContinue).VDDPATH -eq $vddConfig) {
    Remove-Item -Path $vddKey -Recurse -ErrorAction SilentlyContinue
  }
  Remove-Item -Recurse -Force -Path $vddConfig -ErrorAction SilentlyContinue
  Remove-ItemProperty -Path $key -Name VddInstalled, VddCertificate -ErrorAction SilentlyContinue
  Write-Output 'Virtual Display Driver removed.'
}

if ($Action -eq 'uninstall') {
  try { Remove-Vdd } catch { Write-Output "Removing the Virtual Display Driver: $_" }
} else {
  # Before the USB driver, which can stop the script early; it doesn't need it.
  try { Install-Vdd } catch { Write-Output "Installing the Virtual Display Driver: $_" }
}

# --- The USB driver ---

$package = Join-Path $env:windir ('Temp\spanly-driver-' + [guid]::NewGuid())
try {
  # Whatever an earlier install left (an older version, or a repair).
  Remove-SpanlyDriver
  Remove-SpanlyCertificate
  if ($Action -eq 'uninstall') {
    Remove-Item -Path $key -Recurse -ErrorAction SilentlyContinue
    exit 0
  }

  # A copy is signed, so the installed files stay as the package has them; pnputil copies the
  # signed driver package into Windows' driver store.
  New-Item -ItemType Directory -Path $package | Out-Null
  Copy-Item (Join-Path $PSScriptRoot 'spanly-winusb.inf'), (Join-Path $PSScriptRoot 'spanly-winusb.cat') $package
  $catalog = Join-Path $package 'spanly-winusb.cat'

  $signature = Get-AuthenticodeSignature -FilePath $catalog
  if ($signature.Status -eq 'Valid') {
    # A signed release: trust its publisher for driver packages (unless it already is).
    $store = Open-Store 'TrustedPublisher'
    $known = $store.Certificates.Find('FindByThumbprint', $signature.SignerCertificate.Thumbprint, $false).Count
    $store.Close()
    if ($known -eq 0) { Add-SpanlyCertificate $signature.SignerCertificate @('TrustedPublisher') }
  } else {
    $made = New-SelfSignedCertificate -Type CodeSigningCert -Subject 'CN=Spanly USB driver (this PC only)' `
      -CertStoreLocation 'Cert:\LocalMachine\My' -KeyExportPolicy NonExportable -NotAfter (Get-Date).AddYears(50)
    try {
      Add-SpanlyCertificate $made @('Root', 'TrustedPublisher')
      $signed = Set-AuthenticodeSignature -FilePath $catalog -Certificate $made -HashAlgorithm SHA256
      if ($signed.Status -ne 'Valid') { throw "Signing the catalog: $($signed.Status) $($signed.StatusMessage)" }
    } finally {
      Remove-Item -Path "Cert:\LocalMachine\My\$($made.Thumbprint)" -DeleteKey
    }
  }

  # Stages the package, and installs it on a tablet already plugged in in accessory mode.
  & $pnputil /add-driver (Join-Path $package 'spanly-winusb.inf') /install
  # 259: staged, but no such device is plugged in right now; 3010: a restart finishes it.
  if ($LASTEXITCODE -notin 0, 259, 3010) { throw "pnputil failed ($LASTEXITCODE)" }
  Write-Output "Driver installed (pnputil $LASTEXITCODE)."
} catch {
  Write-Output "Failed: $_"
  try { Remove-SpanlyCertificate } catch { Write-Output "Cleaning up: $_" }
} finally {
  Remove-Item -Recurse -Force -Path $package -ErrorAction SilentlyContinue
  Stop-Transcript | Out-Null
}
# Spanly works without the driver too (over Wi-Fi), so a failure never stops the installer.
exit 0
