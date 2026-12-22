; The setup program: the usual setup pages around Spanly's Windows Installer package, which does
; the actual install (and so the uninstall, from Settings > Apps). Built with NSIS by
; scripts/windows/make-setup.ps1:
;   makensis -DVERSION=1.2.3 -DMSI=spanly.msi -DLICENSE=LICENSE -DOUTFILE=Spanly-Setup.exe setup.nsi
; With -DARM64: the setup for Windows on ARM (experimental), around the ARM64 MSI. Each one refuses
; the other kind of PC: the drivers in it are for one kind only.
;
; Spanly updates itself with this setup (src/platform/windows/update.cpp): it runs it with
; /S /UPDATE and quits. Then the setup waits for Spanly to be gone, installs without a page to answer
; (Windows Installer still shows its progress) and starts the new version.
Unicode true
ManifestDPIAware true
SetCompressor /SOLID lzma
RequestExecutionLevel admin

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "WinVer.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"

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
VIAddVersionKey "LegalCopyright" "Copyright 2026 Prachya Saechua (Caigenix) (GPL-3.0-or-later)"

!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TEXT "This installs Spanly ${VERSION}, which uses an Android device as a second screen, and its USB driver for the device's cable connection.$\r$\n$\r$\nOn the device, install the Spanly app. To connect with the cable, turn on USB debugging there (Settings > Developer options)."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${LICENSE}"
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "Start Spanly"
!define MUI_FINISHPAGE_RUN_FUNCTION StartSpanly
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_LANGUAGE "English"

Var Update ; 1 when Spanly started this setup to update itself (/UPDATE)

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
  ${GetParameters} $0
  ClearErrors
  ${GetOptions} $0 "/UPDATE" $1
  ${IfNot} ${Errors}
    StrCpy $Update 1
    Call WaitForSpanly
  ${EndIf}
FunctionEnd

; Spanly quits once it has started this setup: wait (up to 30 s) until it is gone, so Windows
; Installer can replace spanly.exe. Spanly holds Local\Spanly-SingleInstance, and the process that
; reopens it after a crash Local\Spanly-KeepRunning, until they end (src/platform/windows).
Function WaitForSpanly
  StrCpy $2 0
  ${Do}
    System::Call 'kernel32::OpenMutexW(i 0x00100000, i 0, w "Local\Spanly-SingleInstance") p .r0'
    System::Call 'kernel32::OpenMutexW(i 0x00100000, i 0, w "Local\Spanly-KeepRunning") p .r1'
    ${If} $0 == 0
    ${AndIf} $1 == 0
      ${Break}
    ${EndIf}
    System::Call 'kernel32::CloseHandle(p r0)'
    System::Call 'kernel32::CloseHandle(p r1)'
    IntOp $2 $2 + 1
    ${If} $2 >= 120
      ${Break}
    ${EndIf}
    Sleep 250
  ${Loop}
FunctionEnd

; An update has no finish page: the new version starts by itself.
Function .onInstSuccess
  ${If} $Update == 1
    Call StartSpanly
  ${EndIf}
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
