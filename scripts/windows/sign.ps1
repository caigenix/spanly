# Copyright 2026 Prachya Saechua (Caigenix)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Signs files with Azure Artifact Signing the way Microsoft documents it for SignTool
# (learn.microsoft.com/azure/artifact-signing/how-to-signing-integrations): SignTool from the
# Windows SDK Build Tools package, with the Artifact Signing dlib, both from nuget.org at pinned
# versions checked against their SHA-256, and a timestamp from Microsoft's timestamp service. The
# dlib signs in to Azure through the Azure CLI's sign-in (az login, in release.yml) and needs the
# .NET 10 runtime (windows-downloads installs it). The tools are downloaded once per job, into
# RUNNER_TEMP (or TEMP).
#
# Usage: scripts\windows\sign.ps1 -Endpoint https://weu.codesigning.azure.net/ -Account <account>
#          -CertificateProfile <certificate profile> <file>...
# To move to newer tools, change the versions and their SHA-256 below (of the .nupkg files).
param(
  [Parameter(Mandatory)][string]$Endpoint,
  [Parameter(Mandatory)][string]$Account,
  [Parameter(Mandatory)][string]$CertificateProfile,
  [Parameter(Mandatory, ValueFromRemainingArguments)][string[]]$Files
)
$ErrorActionPreference = 'Stop'

$packages = @{
  'Microsoft.Windows.SDK.BuildTools' = @{
    Version = '10.0.28000.3231'
    Sha256  = '8a4264ae5b6294fbe74718f954fe276a5ee88c0df2b2483a6e5f53ce2be963d0'
  }
  'Microsoft.ArtifactSigning.Client' = @{
    Version = '1.0.151'
    Sha256  = '35375a4bc4e1102da729fc3d8d9925f774c3baae6b8b7ff6398d948ca9ab0d8a'
  }
}
$temp = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { $env:TEMP }
$tools = Join-Path $temp 'artifact-signing'

# Download and unpack each package (a .nupkg is a ZIP), unless an earlier call did.
foreach ($id in $packages.Keys) {
  $p = $packages[$id]
  $dir = Join-Path $tools "$id.$($p.Version)"
  if (Test-Path (Join-Path $dir '.done')) { continue }
  New-Item -ItemType Directory -Force $dir | Out-Null
  $lower = $id.ToLowerInvariant()
  $nupkg = Join-Path $tools "$lower.$($p.Version).zip"
  Invoke-WebRequest -UseBasicParsing -OutFile $nupkg `
    -Uri "https://api.nuget.org/v3-flatcontainer/$lower/$($p.Version)/$lower.$($p.Version).nupkg"
  $sum = (Get-FileHash -Algorithm SHA256 $nupkg).Hash.ToLowerInvariant()
  if ($sum -ne $p.Sha256) { throw "$id $($p.Version) has SHA-256 $sum, not the expected $($p.Sha256)" }
  Expand-Archive -LiteralPath $nupkg -DestinationPath $dir -Force
  New-Item -ItemType File (Join-Path $dir '.done') | Out-Null
}
$sdk = $packages['Microsoft.Windows.SDK.BuildTools']
$signtool = Get-ChildItem -Recurse -Filter signtool.exe `
  (Join-Path $tools "Microsoft.Windows.SDK.BuildTools.$($sdk.Version)\bin") |
  Where-Object { $_.Directory.Name -eq 'x64' } | Select-Object -First 1
$client = $packages['Microsoft.ArtifactSigning.Client']
$dlib = Join-Path $tools "Microsoft.ArtifactSigning.Client.$($client.Version)\bin\x64\Azure.CodeSigning.Dlib.dll"
if (-not $signtool -or -not (Test-Path $dlib)) { throw "SignTool or the Artifact Signing dlib is missing from $tools" }

# The account and profile, for the dlib. Only the Azure CLI's sign-in is tried: the others in
# Azure's DefaultAzureCredential would only slow each file down, or fail first.
$metadata = Join-Path $tools 'metadata.json'
@{
  Endpoint               = $Endpoint
  CodeSigningAccountName = $Account
  CertificateProfileName = $CertificateProfile
  CorrelationId          = "$env:GITHUB_REPOSITORY $env:GITHUB_RUN_ID"
  ExcludeCredentials     = @('EnvironmentCredential', 'WorkloadIdentityCredential', 'ManagedIdentityCredential',
    'SharedTokenCacheCredential', 'VisualStudioCredential', 'VisualStudioCodeCredential',
    'AzurePowerShellCredential', 'AzureDeveloperCliCredential', 'InteractiveBrowserCredential')
} | ConvertTo-Json | Set-Content -Encoding utf8 $metadata

& $signtool.FullName sign /v /fd SHA256 /tr http://timestamp.acs.microsoft.com /td SHA256 `
  /dlib $dlib /dmdf $metadata @Files
if ($LASTEXITCODE -ne 0) { throw "SignTool failed (exit code $LASTEXITCODE)" }
