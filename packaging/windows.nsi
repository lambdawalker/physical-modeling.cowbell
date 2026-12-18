Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
Name "Foundry"
OutFile "..\dist\Foundry-${VERSION}-Windows-x64-Setup.exe"
InstallDir "$LOCALAPPDATA\Programs\Foundry"
RequestExecutionLevel user
SetCompressor /SOLID lzma
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "Foundry"
VIAddVersionKey "FileDescription" "Foundry cowbell instrument setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Foundry contributors"
!define UninstallKey "Software\Microsoft\Windows\CurrentVersion\Uninstall\FoundryCowbell"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\Foundry.exe"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "Foundry requires 64-bit Windows."
    Abort
  ${EndIf}
FunctionEnd
Section "Install"
  SetShellVarContext current
  SetOutPath "$INSTDIR"
  File "..\Source\standalone\out\Foundry.exe"
  File "${SDL_DLL}"
  File "..\Source\standalone\out\Foundry.app\Contents\Resources\Notices.txt"
  File "..\Source\standalone\PLAY.txt"
  File "..\Source\fit1.txt"
  File "..\Source\calibrate.py"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\Foundry.lnk" "$INSTDIR\Foundry.exe"
  WriteRegStr HKCU "${UninstallKey}" "DisplayName" "Foundry Cowbell"
  WriteRegStr HKCU "${UninstallKey}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UninstallKey}" "DisplayIcon" "$INSTDIR\Foundry.exe"
  WriteRegStr HKCU "${UninstallKey}" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
  WriteRegDWORD HKCU "${UninstallKey}" "NoModify" 1
  WriteRegDWORD HKCU "${UninstallKey}" "NoRepair" 1
SectionEnd
Section "Uninstall"
  SetShellVarContext current
  Delete "$SMPROGRAMS\Foundry.lnk"
  Delete "$INSTDIR\Foundry.exe"
  Delete "$INSTDIR\SDL2.dll"
  Delete "$INSTDIR\PLAY.txt"
  Delete "$INSTDIR\fit1.txt"
  Delete "$INSTDIR\calibrate.py"
  Delete "$INSTDIR\Notices.txt"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKCU "${UninstallKey}"
SectionEnd
