; Yomi-Game Mod Launcher 0.1.0 - NSIS installer (owner: Claude)
; One setup.exe for x86 / x64 / ARM64: picks the native build at install time. Works on Windows 7 SP1+.
Unicode true
SetCompressor /SOLID lzma
ManifestDPIAware true
ManifestSupportedOS all

!define APPNAME   "Yomi-Game Mod Launcher"
!define APPEXE    "YomiGameModLauncher.exe"
!define VERSION   "0.1.0"
!define PUBLISHER "Yomi-Project"
!define URL       "https://github.com/YomiHub-Project/Yomi-Game-Mode"
!define UNINSTKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\YomiGameModLauncher"
!ifndef BUILD
  !define BUILD "..\build"
!endif
!ifndef OUTFILE
  !define OUTFILE "..\Output\YomiGameModLauncher-${VERSION}-Setup.exe"
!endif

Name "${APPNAME} ${VERSION}"
OutFile "${OUTFILE}"
!ifdef SIGN_SCRIPT
  !finalize 'powershell -NoProfile -ExecutionPolicy Bypass -File "${SIGN_SCRIPT}" -File "%1"' = 0
  !uninstfinalize 'powershell -NoProfile -ExecutionPolicy Bypass -File "${SIGN_SCRIPT}" -File "%1"' = 0
!endif
InstallDir "$PROGRAMFILES\${APPNAME}"
InstallDirRegKey HKLM "${UNINSTKEY}" "InstallLocation"
RequestExecutionLevel admin
BrandingText "${APPNAME} ${VERSION} - ${PUBLISHER}"
VIProductVersion "0.1.0.0"
VIAddVersionKey "ProductName" "${APPNAME}"
VIAddVersionKey "FileDescription" "${APPNAME} Setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "CompanyName" "${PUBLISHER}"
VIAddVersionKey "LegalCopyright" "GPL-3.0"

!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
!include "WinVer.nsh"

!define MUI_ICON "..\res\app.ico"
!define MUI_UNICON "..\res\app.ico"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\${APPEXE}"
!define MUI_FINISHPAGE_LINK "GitHub: YomiHub-Project/Yomi-Game-Mode"
!define MUI_FINISHPAGE_LINK_LOCATION "${URL}"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_COMPONENTS
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "Vietnamese"
!insertmacro MUI_LANGUAGE "English"

LangString SecApp ${LANG_VIETNAMESE} "Yomi-Game Mod Launcher (bắt buộc)"
LangString SecApp ${LANG_ENGLISH}    "Yomi-Game Mod Launcher (required)"
LangString SecDesk ${LANG_VIETNAMESE} "Lối tắt trên Desktop"
LangString SecDesk ${LANG_ENGLISH}    "Desktop shortcut"
LangString SecData ${LANG_VIETNAMESE} "Xoá cả dữ liệu người dùng (mod, preset, nhật ký)"
LangString SecData ${LANG_ENGLISH}    "Also delete user data (mods, presets, logs)"
LangString NeedWin7 ${LANG_VIETNAMESE} "Cần Windows 7 SP1 trở lên."
LangString NeedWin7 ${LANG_ENGLISH}    "Windows 7 SP1 or newer is required."

Function .onInit
  !insertmacro MUI_LANGDLL_DISPLAY
  ${IfNot} ${AtLeastWin7}
    MessageBox MB_ICONSTOP "$(NeedWin7)"
    Abort
  ${EndIf}
  ${If} ${IsNativeARM64}
    StrCpy $INSTDIR "$PROGRAMFILES64\${APPNAME}"
  ${ElseIf} ${RunningX64}
    StrCpy $INSTDIR "$PROGRAMFILES64\${APPNAME}"
  ${EndIf}
FunctionEnd

Section "!$(SecApp)" SEC_APP
  SectionIn RO
  ; 0.0.9: never install over the MSI edition (marker written by installer\wix); both would own the same files.
  ${If} ${FileExists} "$INSTDIR\install_source.msi"
    MessageBox MB_ICONSTOP "Thư mục này đang có bản cài MSI của Yomi-Game Mod Launcher. Hãy gỡ bản MSI (Cài đặt > Ứng dụng) trước khi dùng Setup.exe.$\n$\nThis folder holds the MSI edition. Uninstall it first (Settings > Apps), then run Setup.exe." /SD IDOK
    Abort
  ${EndIf}
  SetOutPath "$INSTDIR"
  ; Close a running instance (single-instance app) before overwriting files.
  nsExec::Exec 'taskkill /IM "${APPEXE}" /F'
  ${If} ${IsNativeARM64}
    File "/oname=${APPEXE}" "${BUILD}\YomiGameModLauncher-arm64.exe"
    File "..\third_party\webview2\arm64\WebView2Loader.dll"   ; 0.1.0 in-app mod browser (BSD-3-Clause, Microsoft)
    SetOutPath "$INSTDIR\7z"
    File "..\third_party\7zip\bin\arm64\7zz.exe"
    StrCpy $0 "ARM64"
  ${ElseIf} ${RunningX64}
    File "/oname=${APPEXE}" "${BUILD}\YomiGameModLauncher-x64.exe"
    File "..\third_party\webview2\x64\WebView2Loader.dll"   ; 0.1.0 in-app mod browser (BSD-3-Clause, Microsoft)
    SetOutPath "$INSTDIR\7z"
    File "..\third_party\7zip\bin\x64\7zz.exe"
    StrCpy $0 "x64"
  ${Else}
    File "/oname=${APPEXE}" "${BUILD}\YomiGameModLauncher-x86.exe"
    File "..\third_party\webview2\x86\WebView2Loader.dll"   ; 0.1.0 in-app mod browser (BSD-3-Clause, Microsoft)
    SetOutPath "$INSTDIR\7z"
    File "..\third_party\7zip\bin\x86\7zz.exe"
    StrCpy $0 "x86"
  ${EndIf}
  File "..\third_party\7zip\License.txt"
  SetOutPath "$INSTDIR"
  File "${BUILD}\YomiLoader64.exe"
  File "..\LICENSE"
  SetOutPath "$INSTDIR\docs"
  File "..\docs\EXTENSION_GUIDE.html"
  SetOutPath "$INSTDIR\tools\ORFix"
  File "..\tools\ORFix\ORFix.ini"
  File "..\tools\ORFix\LICENSE"
  File "..\tools\ORFix\README.txt"
  ; 0.0.7: native GI FPS unlocker (xiaonian233, MIT) - built + signed by BUILD_WIN_0.0.7
  SetOutPath "$INSTDIR\tools\FpsUnlock"
  File "${BUILD}\tools\FpsUnlock\unlockfps.exe"
  File "..\tools\FpsUnlock\LICENSE"
  File "..\tools\FpsUnlock\README.txt"
  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  ; 0.0.3: per-machine install -> shortcuts for all users. Remove per-user shortcuts left by 0.0.1/0.0.2.
  SetShellVarContext current
  Delete "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\Uninstall ${APPNAME}.lnk"
  RMDir "$SMPROGRAMS\${APPNAME}"
  Delete "$DESKTOP\${APPNAME}.lnk"
  SetShellVarContext all
  CreateDirectory "$SMPROGRAMS\${APPNAME}"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk" "$INSTDIR\${APPEXE}"
  CreateShortCut "$SMPROGRAMS\${APPNAME}\Uninstall ${APPNAME}.lnk" "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "${UNINSTKEY}" "DisplayName" "${APPNAME}"
  WriteRegStr HKLM "${UNINSTKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${UNINSTKEY}" "Publisher" "${PUBLISHER}"
  WriteRegStr HKLM "${UNINSTKEY}" "URLInfoAbout" "${URL}"
  WriteRegStr HKLM "${UNINSTKEY}" "HelpLink" "${URL}/issues"
  WriteRegStr HKLM "${UNINSTKEY}" "DisplayIcon" "$INSTDIR\${APPEXE}"
  WriteRegStr HKLM "${UNINSTKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${UNINSTKEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "${UNINSTKEY}" "Architecture" "$0"
  WriteRegDWORD HKLM "${UNINSTKEY}" "NoModify" 1
  WriteRegDWORD HKLM "${UNINSTKEY}" "NoRepair" 1
  WriteRegDWORD HKLM "${UNINSTKEY}" "EstimatedSize" 3500
SectionEnd

Section "$(SecDesk)" SEC_DESK
  SetShellVarContext all
  CreateShortCut "$DESKTOP\${APPNAME}.lnk" "$INSTDIR\${APPEXE}"
SectionEnd

Section "un.!$(SecApp)" UNSEC_APP
  SectionIn RO
  nsExec::Exec 'taskkill /IM "${APPEXE}" /F'
  Delete "$INSTDIR\${APPEXE}"
  Delete "$INSTDIR\YomiLoader64.exe"
  Delete "$INSTDIR\WebView2Loader.dll"
  Delete "$INSTDIR\LICENSE"
  Delete "$INSTDIR\7z\7zz.exe"
  Delete "$INSTDIR\7z\License.txt"
  RMDir "$INSTDIR\7z"
  Delete "$INSTDIR\docs\EXTENSION_GUIDE.html"
  RMDir "$INSTDIR\docs"
  Delete "$INSTDIR\tools\ORFix\ORFix.ini"
  Delete "$INSTDIR\tools\ORFix\LICENSE"
  Delete "$INSTDIR\tools\ORFix\README.txt"
  RMDir "$INSTDIR\tools\ORFix"
  Delete "$INSTDIR\tools\FpsUnlock\unlockfps.exe"
  Delete "$INSTDIR\tools\FpsUnlock\LICENSE"
  Delete "$INSTDIR\tools\FpsUnlock\README.txt"
  RMDir "$INSTDIR\tools\FpsUnlock"
  RMDir "$INSTDIR\tools"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  SetShellVarContext all
  Delete "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\Uninstall ${APPNAME}.lnk"
  RMDir "$SMPROGRAMS\${APPNAME}"
  Delete "$DESKTOP\${APPNAME}.lnk"
  SetShellVarContext current
  Delete "$SMPROGRAMS\${APPNAME}\${APPNAME}.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\Uninstall ${APPNAME}.lnk"
  RMDir "$SMPROGRAMS\${APPNAME}"
  Delete "$DESKTOP\${APPNAME}.lnk"
  DeleteRegKey HKLM "${UNINSTKEY}"
SectionEnd

Section /o "un.$(SecData)" UNSEC_DATA
  SetShellVarContext current
  RMDir /r "$LOCALAPPDATA\YomiGameModLauncher"
SectionEnd
