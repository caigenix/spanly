; The setup program: the usual setup pages around Spanly's Windows Installer package, which does
; the actual install (and so the uninstall, from Settings > Apps). Built with NSIS by
; scripts/windows/make-setup.ps1:
;   makensis -DVERSION=1.2.3 -DMSI=spanly.msi -DLICENSE=LICENSE -DOUTFILE=Spanly-Setup.exe setup.nsi
; With -DARM64: the setup for Windows on ARM (experimental), around the ARM64 MSI. Each one refuses
; the other kind of PC: the drivers in it are for one kind only.
Unicode true
ManifestDPIAware true
SetCompressor /SOLID lzma
RequestExecutionLevel admin

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "WinVer.nsh"
!include "x64.nsh"

Name "Spanly"
OutFile "${OUTFILE}"
!ifdef ARM64
BrandingText "Spanly ${VERSION} for Windows on ARM (experimental)"
!else
BrandingText "Spanly ${VERSION}"
!endif
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "Spanly"
VIAddVersionKey "CompanyName" "caigenix"
VIAddVersionKey "FileDescription" "Spanly setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "The Spanly Authors (GPL-3.0-or-later)"

!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TEXT "This installs Spanly ${VERSION}, which uses an Android tablet as a second screen, and its USB driver for the tablet's cable connection.$\r$\n$\r$\nOn the tablet, install the Spanly app. To connect with the cable, turn on USB debugging there (Settings > Developer options)."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${LICENSE}"
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "Start Spanly"
!define MUI_FINISHPAGE_RUN_FUNCTION StartSpanly
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "English"

Function .onInit
  ${IfNot} ${RunningX64}
  ${OrIfNot} ${AtLeastWin10}
    MessageBox MB_ICONSTOP "Spanly needs 64-bit Windows 10 or 11."
    Abort
  ${EndIf}
!ifdef ARM64
  ${IfNot} ${IsNativeARM64}
    MessageBox MB_ICONSTOP "This is Spanly for Windows on ARM. This PC needs spanly-windows-x86_64-setup.exe instead."
    Abort
  ${EndIf}
!else
  ${If} ${IsNativeARM64}
    MessageBox MB_ICONSTOP "This PC has an ARM processor: it needs Spanly for Windows on ARM (spanly-windows-arm64-setup.exe, experimental)."
    Abort
  ${EndIf}
!endif
FunctionEnd

Section "Spanly"
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "/oname=spanly.msi" "${MSI}"
  DetailPrint "Installing Spanly and its USB driver..."
  ExecWait '"$SYSDIR\msiexec.exe" /i "$PLUGINSDIR\spanly.msi" /passive /norestart' $0
  ${If} $0 = 3010
    DetailPrint "Done. Restart Windows to finish."
  ${ElseIf} $0 <> 0
    MessageBox MB_ICONSTOP "Spanly could not be installed (Windows Installer error $0)."
    Abort
  ${EndIf}
SectionEnd

; This setup runs as an administrator; Spanly should run as the user, so Explorer starts it.
Function StartSpanly
  Exec '"$WINDIR\explorer.exe" "$PROGRAMFILES64\Spanly\spanly.exe"'
FunctionEnd
