Unicode true
ManifestDPIAware true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "Sections.nsh"
!define VER "1.0.0"
!define UNKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Tupsarru"
!define RUNKEY "Software\Microsoft\Windows\CurrentVersion\Run"
Name "$(S_NAME)"
OutFile "..\dist\Tupsarru-Setup-1.0.exe"
InstallDir "$LOCALAPPDATA\Programs\Tupsarru"
RequestExecutionLevel user          ; installs for the current user only, no administrator password
SetCompressor /SOLID lzma
BrandingText "Ṭupšarru ${VER}"
!define MUI_ICON "..\build\on.ico"
!define MUI_UNICON "..\build\off.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "side.bmp"
!define MUI_COMPONENTSPAGE_NODESC
!define MUI_FINISHPAGE_RUN "$INSTDIR\Tupsarru.exe"
!define MUI_FINISHPAGE_RUN_TEXT "$(S_RUN)"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
; English first: it is what Windows in any fourth language falls back to
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "TradChinese"
!insertmacro MUI_LANGUAGE "SimpChinese"
!insertmacro MUI_RESERVEFILE_LANGDLL
SetFont /LANG=1033 "Segoe UI" 9
SetFont /LANG=1028 "Microsoft JhengHei UI" 9
SetFont /LANG=2052 "Microsoft YaHei UI" 9

LangString S_NAME 1033 "Ṭupšarru Cuneiform Input"
LangString S_NAME 1028 "Ṭupšarru 楔形文字輸入"
LangString S_NAME 2052 "Ṭupšarru 楔形文字输入"
LangString S_MAIN 1033 "Ṭupšarru (required)"
LangString S_MAIN 1028 "Ṭupšarru（必裝）"
LangString S_MAIN 2052 "Ṭupšarru（必装）"
LangString S_DESK 1033 "Desktop icon"
LangString S_DESK 1028 "桌面圖示"
LangString S_DESK 2052 "桌面图标"
LangString S_AUTO 1033 "Start with Windows"
LangString S_AUTO 1028 "開機時自動啟動"
LangString S_AUTO 2052 "开机自动启动"
LangString S_RUN 1033 "Open Ṭupšarru now"
LangString S_RUN 1028 "現在就開啟"
LangString S_RUN 2052 "现在就打开"

VIProductVersion "1.0.0.0"
!macro VINFO L
  VIAddVersionKey /LANG=${L} "ProductName" "Tupsarru"
  VIAddVersionKey /LANG=${L} "FileDescription" "Tupsarru Setup"
  VIAddVersionKey /LANG=${L} "FileVersion" "${VER}"
  VIAddVersionKey /LANG=${L} "ProductVersion" "${VER}"
  VIAddVersionKey /LANG=${L} "LegalCopyright" ""
!macroend
!insertmacro VINFO 1033
!insertmacro VINFO 1028
!insertmacro VINFO 2052

!macro CLOSE_RUNNING
  FindWindow $0 "TupsarruMain"
  ${If} $0 <> 0
    SendMessage $0 0x8009 0 0 /TIMEOUT=3000      ; WM_TP_QUIT
    Sleep 800
  ${EndIf}
!macroend

; The shortcut carries the name of the language chosen at install time.
!macro DELETE_LINKS DIR
  Delete "${DIR}\Ṭupšarru 楔形文字输入.lnk"
  Delete "${DIR}\Ṭupšarru 楔形文字輸入.lnk"
  Delete "${DIR}\Ṭupšarru Cuneiform Input.lnk"
!macroend

; the program's own language setting (0 简体, 1 繁體, 2 English) -> $LANGUAGE ; sets $9 to 1 if there is one
!macro LANG_FROM_PROGRAM
  StrCpy $9 0
  ClearErrors
  ReadRegDWORD $8 HKCU "Software\Tupsarru" "Lang"
  ${IfNot} ${Errors}
    StrCpy $9 1
    ${Select} $8
      ${Case} 0
        StrCpy $LANGUAGE 2052
      ${Case} 1
        StrCpy $LANGUAGE 1028
      ${CaseElse}
        StrCpy $LANGUAGE 1033
    ${EndSelect}
  ${EndIf}
!macroend

Section "$(S_MAIN)" SEC_MAIN
  SectionIn RO
  !insertmacro CLOSE_RUNNING
  SetOutPath "$INSTDIR"
  File "..\build\Tupsarru.exe"
  SetOutPath "$INSTDIR\fonts"
  File "..\fonts\NotoSansCuneiform-Regular.ttf"
  File "..\fonts\Assurbanipal.ttf"
  File "..\fonts\Esagil.ttf"
  File "..\fonts\Santakku.ttf"
  File "..\fonts\UllikummiA.ttf"
  File "..\fonts\README.txt"
  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  !insertmacro DELETE_LINKS "$SMPROGRAMS"
  !insertmacro DELETE_LINKS "$DESKTOP"
  CreateShortcut "$SMPROGRAMS\$(S_NAME).lnk" "$INSTDIR\Tupsarru.exe"
  ${Select} $LANGUAGE
    ${Case} 2052
      WriteRegDWORD HKCU "Software\Tupsarru" "Lang" 0
    ${Case} 1028
      WriteRegDWORD HKCU "Software\Tupsarru" "Lang" 1
    ${CaseElse}
      WriteRegDWORD HKCU "Software\Tupsarru" "Lang" 2
  ${EndSelect}
  WriteRegStr HKCU "${UNKEY}" "DisplayName" "$(S_NAME)"
  WriteRegStr HKCU "${UNKEY}" "DisplayVersion" "${VER}"
  WriteRegStr HKCU "${UNKEY}" "DisplayIcon" "$INSTDIR\Tupsarru.exe"
  WriteRegStr HKCU "${UNKEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "${UNKEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegStr HKCU "${UNKEY}" "InstallLocation" "$INSTDIR"
  WriteRegDWORD HKCU "${UNKEY}" "EstimatedSize" 6000
  WriteRegDWORD HKCU "${UNKEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNKEY}" "NoRepair" 1
SectionEnd
Section "$(S_DESK)" SEC_DESK
  CreateShortcut "$DESKTOP\$(S_NAME).lnk" "$INSTDIR\Tupsarru.exe"
SectionEnd
Section "$(S_AUTO)" SEC_AUTO
  WriteRegStr HKCU "${RUNKEY}" "Tupsarru" '"$INSTDIR\Tupsarru.exe" /tray'
SectionEnd

Function .onInit
  !insertmacro LANG_FROM_PROGRAM
  ${If} $9 = 0
  ${AndIfNot} ${Silent}
    LangDLL::LangDialog "Tupsarru" "语言　　語言　　Language" A "简体中文" 2052 "繁體中文" 1028 "English" 1033 ""
    Pop $LANGUAGE
    ${If} $LANGUAGE == "cancel"
      Abort
    ${EndIf}
  ${EndIf}
  ; updating: keep what was chosen before
  ReadRegStr $1 HKCU "${UNKEY}" "InstallLocation"
  ${If} $1 != ""
    ReadRegStr $2 HKCU "${RUNKEY}" "Tupsarru"
    ${If} $2 == ""
      !insertmacro UnselectSection ${SEC_AUTO}
    ${EndIf}
    ${IfNot} ${FileExists} "$DESKTOP\Ṭupšarru*.lnk"
      !insertmacro UnselectSection ${SEC_DESK}
    ${EndIf}
  ${EndIf}
FunctionEnd

Function un.onInit
  !insertmacro LANG_FROM_PROGRAM
FunctionEnd

Section "Uninstall"
  !insertmacro CLOSE_RUNNING
  Delete "$INSTDIR\Tupsarru.exe"
  Delete "$INSTDIR\fonts\NotoSansCuneiform-Regular.ttf"
  Delete "$INSTDIR\fonts\Assurbanipal.ttf"
  Delete "$INSTDIR\fonts\Esagil.ttf"
  Delete "$INSTDIR\fonts\Santakku.ttf"
  Delete "$INSTDIR\fonts\UllikummiA.ttf"
  Delete "$INSTDIR\fonts\README.txt"
  RMDir "$INSTDIR\fonts"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  !insertmacro DELETE_LINKS "$SMPROGRAMS"
  !insertmacro DELETE_LINKS "$DESKTOP"
  DeleteRegValue HKCU "${RUNKEY}" "Tupsarru"
  DeleteRegKey HKCU "Software\Tupsarru"
  DeleteRegKey HKCU "${UNKEY}"
SectionEnd
