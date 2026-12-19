# Releasing

## Versions

The version comes from the git tag (`v1.2.3` → 1.2.3; between tags, e.g. `1.2.3-4-gabc1234`: 4
commits after v1.2.3), read by `cmake/Version.cmake` when CMake configures; without git or tags it
is `0.0.0-dev`. The release workflow sets `SPANLY_VERSION` to the tag it builds, and
`-DSPANLY_VERSION=...` works too.

Pushing a tag like `v0.2.0` (or `v0.2.0-beta.1` for a pre-release) builds everything with that
version and publishes a GitHub release with `Spanly-mac.dmg` and the Windows and Linux downloads.
Or run **Actions → Bump version** with major, minor or patch: it tags the head of the branch with
the next version after the latest release tag (v0.0.1, v0.1.0 or v1.0.0 when there is none) and
starts the release.

```mermaid
flowchart LR
    bump["Actions › Bump version<br/>major, minor or patch"] --> tag["Tag v1.2.3"]
    push["git push origin v1.2.3<br/>or v1.2.3-beta.1"] --> tag
    tag --> workflow["Release workflow<br/>SPANLY_VERSION = the tag"]
    workflow --> mac["Mac: universal Spanly.app,<br/>signed and notarized,<br/>Spanly-mac.dmg"]
    workflow --> linux["Linux x86_64 and aarch64:<br/>.deb, .rpm, .tar.gz"]
    workflow --> windows["Windows x64 and arm64:<br/>setup .exe, .msi, .zip, signed"]
    mac --> publish["Publish: sign spanly-update.txt,<br/>create the GitHub release"]
    linux --> publish
    windows --> publish
```

A tag with a `-` in it (`v1.2.0-beta.1`) makes a pre-release, which is never offered as an update.
The release notes are `packaging/release-notes.md` (which download is which) followed by GitHub's
list of changes.

## What the programs say about themselves

Every build carries its version, from the same tag:

| Where | The version | Also |
|---|---|---|
| `spanly --version` (every system) | the whole version: `1.2.3`, `1.2.3-beta.1`, `1.2.3-4-gabc1234` | on Windows, where `spanly.exe` has no console, pipe it: `spanly --version \| more` |
| Windows `spanly.exe` (Properties › Details) | `FileVersion` and `ProductVersion`: 1.2.3.0 as numbers and the whole version as text (`packaging/windows/spanly.rc.in`) | `ProductName`, `FileDescription`, `CompanyName`, `LegalCopyright`, `OriginalFilename`; the icon; the manifest (`packaging/windows/spanly.manifest`); the Artifact Signing signature, once set up |
| Windows setup `.exe` | `VIProductVersion` and the version texts (`packaging/windows/setup.nsi`) | the same names and copyright; signed |
| Windows `.msi` | `ProductVersion` 1.2.3 (`packaging/windows/msi`) | `Manufacturer`; one `UpgradeCode`, so a newer version replaces an older one; signed |
| Mac `Spanly.app` (Get Info) | `CFBundleShortVersionString` and `CFBundleVersion`: 1.2.3 (`packaging/macos/Info.plist.in`) | bundle ID `com.caigenix.spanly`, the oldest macOS it runs on, `NSHumanReadableCopyright`; the Developer ID signature and notarization ticket, once set up |
| Linux `.deb` and `.rpm` | the package version: `1.2.3`, `1.2.0~beta.1`, `1.2.3+4.gabc1234`, which dpkg and rpm put in order (`cmake/Packaging.cmake`) | maintainer, license, home page, dependencies |
| Linux `spanly` | only `--version`: Linux programs have no version resource | |
| `spanly-update.txt` | `version 1.2.3`, signed | each download's size and SHA-256 |

Only `MAJOR.MINOR.PATCH` fits the numeric fields (Windows, the Mac's bundle versions, the MSI), so
a pre-release and its release share those numbers; the text fields, `--version` and the Linux
packages tell them apart.

## Update signing

Each release also has `spanly-update.txt`: its version and each download's size, SHA-256 and
address, signed with a P-256 key (`scripts/make-update-file.sh`; the format is in
`src/core/update.hpp`). Spanly reads the latest release's
(`releases/latest/download/spanly-update.txt`, so pre-releases are never offered; this needs the
releases to be public) and installs a download only if the file's signature checks out with the
public key built into it, `packaging/update-key.pem`, its version is newer, and the download
matches ([Pairing and security](authentication.md#updates)). A build without that key, or of code
between releases, offers no updates. To set it up, once:

```sh
scripts/make-update-key.sh ~/spanly-update-signing-key.pem   # writes packaging/update-key.pem: commit it
gh secret set UPDATE_SIGNING_KEY < ~/spanly-update-signing-key.pem
```

Keep the private key safe and out of the repository: anyone who has it can make every copy of
Spanly install what they like. Making a new pair cuts off the copies built with the old one: their
users then install the next version by hand once. To try an update, build with
`-DSPANLY_UPDATE_KEY=<a public key>` and run Spanly with `SPANLY_UPDATE_URL` pointing at an update
file signed with its private key; any version then checks it.

## Mac signing and notarization

With these repository secrets, the Mac app is signed with a Developer ID and notarized, and the
disk image is signed, notarized and stapled: `MACOS_CERTIFICATE_P12` (base64 .p12),
`MACOS_CERTIFICATE_PASSWORD`, `MACOS_SIGN_IDENTITY`, `NOTARY_KEY_P8`, `NOTARY_KEY_ID`,
`NOTARY_ISSUER_ID`. Without them the app is ad-hoc signed and not notarized.

## Windows releases

The Windows downloads are made on the Windows CI runner (`.github/actions/windows-downloads`) with
what Windows has built in, plus NSIS: `scripts/windows/make-payload.ps1` collects the build and
catalogs the USB driver package (Inf2Cat, from the Windows Driver Kit); `make-msi.ps1` writes the
MSI from scratch (its tables are in `packaging/windows/msi`, in Windows Installer's own `.idt`
format; makecab and Windows Installer's scripting interface put it together; no WiX); and
`make-setup.ps1` builds the setup program (`packaging/windows/setup.nsi`) and the ZIP. CI makes
them unsigned for every change, kept with the run as `spanly-windows`. To make them on a PC with
the Windows Driver Kit and NSIS, run the three scripts in that order after
`cmake --workflow windows-release` (each one's usage is at its top).

Releases sign `spanly.exe`, the driver catalog, the MSI and the setup program with
[Azure Artifact Signing](https://learn.microsoft.com/azure/artifact-signing/) (about $10 a
month; see Microsoft's page for who can sign up), with SignTool and Microsoft's Artifact Signing
dlib from nuget.org (`scripts/windows/sign.ps1`), after the release job signs in to Azure with the
Azure CLI. Signed releases also sign the driver catalog, so the installer
doesn't need to make a certificate for it on each PC (`packaging/windows/driver/driver.ps1`).
To turn signing on:

1. Create an Artifact Signing account, its identity validation and a Public Trust certificate
   profile. Create an Entra app registration with a federated credential for this repository's
   `release` environment (GitHub Actions; the release job runs in it), and give it the
   *Artifact Signing Certificate Profile Signer* role on the certificate profile.
2. Repository secrets: `AZURE_CLIENT_ID`, `AZURE_TENANT_ID`, `AZURE_SUBSCRIPTION_ID`.
3. Repository variables: `ARTIFACT_SIGNING_ENDPOINT` (the account's endpoint URL, e.g.
   `https://weu.codesigning.azure.net/`), `ARTIFACT_SIGNING_ACCOUNT`, `ARTIFACT_SIGNING_PROFILE`.
