# Adds or removes Spanly's USB driver package (spanly-winusb.inf: Microsoft's WinUSB for Android
# tablets in USB accessory mode). The Spanly installer (MSI) runs it as the local system account:
#   driver.ps1 install    after the files are in place (also on repair)
#   driver.ps1 uninstall  before they are removed (also when upgrading)
#
# Windows installs a driver package only from a signed catalog, by a publisher it trusts. A release
# signed in CI brings its own signature, and this trusts that certificate. Otherwise it does what
# Zadig does: a certificate made here, on this PC, signs the catalog, Windows is told to trust it,
# and its private key is deleted at once, so it can never sign anything else. Uninstalling removes
# the driver and the certificate. What it did goes to %windir%\Temp\spanly-driver.log.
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
  Remove-Item -Path $key -Recurse -ErrorAction SilentlyContinue
}

$package = Join-Path $env:windir ('Temp\spanly-driver-' + [guid]::NewGuid())
try {
  # Whatever an earlier install left (an older version, or a repair).
  Remove-SpanlyDriver
  Remove-SpanlyCertificate
  if ($Action -eq 'uninstall') { exit 0 }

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
