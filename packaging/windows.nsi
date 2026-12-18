Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
Var VSTDir
Var OldVSTDir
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
!define MUI_PAGE_HEADER_TEXT "Choose the VST3 folder"
!define MUI_PAGE_HEADER_SUBTEXT "Install Foundry and Foundry Multi for your DAW."
!define MUI_DIRECTORYPAGE_VARIABLE $VSTDir
!define MUI_DIRECTORYPAGE_TEXT_TOP "Choose a writable folder your DAW scans for VST3 plug-ins. The default folder is for your Windows account. The standalone app will be installed separately."
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "VST3 plug-in folder"
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckVSTDir
!insertmacro MUI_PAGE_DIRECTORY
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
  ReadRegStr $OldVSTDir HKCU "${UninstallKey}" "VST3Dir"
  StrCpy $VSTDir "$OldVSTDir"
  ${If} $VSTDir == ""
    StrCpy $VSTDir "$LOCALAPPDATA\Programs\Common\VST3"
  ${EndIf}
  ${GetParameters} $0
  ${GetOptions} $0 "/VST3DIR=" $1
  ${IfNot} ${Errors}
    StrCpy $VSTDir "$1"
  ${EndIf}
  ClearErrors
FunctionEnd

Function CheckVSTDir
  ClearErrors
  CreateDirectory "$VSTDir"
  GetTempFileName $0 "$VSTDir"
  ${If} ${Errors}
    MessageBox MB_ICONSTOP "Choose a VST3 folder you have permission to write to." /SD IDOK
    SetErrorLevel 1
    Abort
  ${EndIf}
  Delete "$0"
  GetFullPathName $VSTDir "$VSTDir"
  SetErrorLevel 0
FunctionEnd

!macro RemovePlugin DIR NAME
  Delete "${DIR}\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3"
  RMDir "${DIR}\${NAME}.vst3\Contents\x86_64-win"
  RMDir "${DIR}\${NAME}.vst3\Contents"
  RMDir "${DIR}\${NAME}.vst3"
!macroend

Section "Install"
  Call CheckVSTDir
  SetOutPath "$VSTDir\Foundry.vst3\Contents\x86_64-win"
  File "..\bin\windows\Foundry.vst3\Contents\x86_64-win\Foundry.vst3"
  SetOutPath "$VSTDir\FoundryMulti.vst3\Contents\x86_64-win"
  File "..\bin\windows\FoundryMulti.vst3\Contents\x86_64-win\FoundryMulti.vst3"
  ${If} $OldVSTDir != ""
  ${AndIf} $OldVSTDir != $VSTDir
    !insertmacro RemovePlugin "$OldVSTDir" Foundry
    !insertmacro RemovePlugin "$OldVSTDir" FoundryMulti
  ${EndIf}
  WriteRegStr HKCU "${UninstallKey}" "VST3Dir" "$VSTDir"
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
  ReadRegStr $VSTDir HKCU "${UninstallKey}" "VST3Dir"
  ${If} $VSTDir != ""
    !insertmacro RemovePlugin "$VSTDir" Foundry
    !insertmacro RemovePlugin "$VSTDir" FoundryMulti
  ${EndIf}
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
