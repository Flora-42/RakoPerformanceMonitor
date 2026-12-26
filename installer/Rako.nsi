Unicode true
RequestExecutionLevel user
ManifestDPIAware true
ManifestSupportedOS all
SetCompressor /SOLID zlib
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!include "WinVer.nsh"
!include "FileFunc.nsh"

!define PRODUCT "Rako's Performance Monitor"
!define APP "RakoPerformanceMonitor.exe"
!define UNEXE "Uninstall-Rako.exe"
!define LINK "Rako's Performance Monitor.lnk"
!define RUNKEY "Software\Microsoft\Windows\CurrentVersion\Run"
!define RUNNAME "RakoPerformanceMonitor"

!ifndef TESTROOT
 !define DEST "$LOCALAPPDATA\Programs\RakoPerformanceMonitor"
 !define REGKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\RakoPerformanceMonitor"
 !define START "$SMPROGRAMS"
 !define DESK "$DESKTOP"
 OutFile "..\RakoPerformanceMonitor-Setup-${VERSION}-x64.exe"
!else
 ; The verification build has its own temporary files and registry namespace.
 !define DEST "${TESTROOT}\App"
 !define REGKEY "Software\RakoSetupTest-${TESTID}"
 !define START "${TESTROOT}\Menu"
 !define DESK "${TESTROOT}\Desktop"
 OutFile "${TESTROOT}\RakoTestPackage.exe"
!endif

Name "${PRODUCT}"
BrandingText "Rako   /   ${VERSION}   x64"
InstallDir "${DEST}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "${PRODUCT}"
VIAddVersionKey "CompanyName" "Rako"
VIAddVersionKey "FileDescription" "${PRODUCT} Setup (x64)"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Rako"

!define MUI_ICON "..\resources\monitor.ico"
!define MUI_UNICON "..\resources\monitor.ico"
!define MUI_ABORTWARNING
!define MUI_LANGDLL_ALWAYSSHOW
!define MUI_LANGDLL_ALLLANGUAGES
!define MUI_LANGDLL_WINDOWTITLE "Rako Monitor   /   Language"
!define MUI_LANGDLL_INFO "请选择安装语言 / Choose the setup language"
!define MUI_LANGDLL_REGISTRY_ROOT HKCU
!define MUI_LANGDLL_REGISTRY_KEY "${REGKEY}"
!define MUI_LANGDLL_REGISTRY_VALUENAME "SetupLanguage"
!define MUI_WELCOMEPAGE_TEXT "$(Welcome)"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\${APP}"
!define MUI_FINISHPAGE_RUN_TEXT "$(Launch)"
!define MUI_FINISHPAGE_TEXT "$(Done)"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "SimpChinese"
!insertmacro MUI_LANGUAGE "English"

LangString Welcome ${LANG_SIMPCHINESE} "即将为当前用户安装 ${PRODUCT} ${VERSION}（x64）。$\r$\n$\r$\n安装位置$\r$\n$INSTDIR$\r$\n$\r$\n安装会创建开始菜单快捷方式，桌面快捷方式可选。不会开启登录自启动。$\r$\n$\r$\n如果程序正在运行，请先在托盘中退出。"
LangString Welcome ${LANG_ENGLISH} "Install ${PRODUCT} ${VERSION} (x64) for your account.$\r$\n$\r$\nDestination$\r$\n$INSTDIR$\r$\n$\r$\nA Start menu shortcut is included. A desktop shortcut is optional. Setup leaves sign-in preferences unchanged.$\r$\n$\r$\nExit any running copy from the tray before continuing."
LangString Launch ${LANG_SIMPCHINESE} "启动 Rako 性能监控器"
LangString Launch ${LANG_ENGLISH} "Run ${PRODUCT}"
LangString Done ${LANG_SIMPCHINESE} "安装完成。可从开始菜单启动程序。$\r$\n$\r$\n双击托盘图标打开设置。右键图标可在「语言 / Language」中切换中英文。"
LangString Done ${LANG_ENGLISH} "Setup is complete. Open Rako from the Start menu.$\r$\n$\r$\nDouble-click the tray icon for settings. To switch the app to English, right-click the tray icon and choose 语言 / Language → English."
LangString Main ${LANG_SIMPCHINESE} "主程序和开始菜单快捷方式"
LangString Main ${LANG_ENGLISH} "Application and Start menu shortcut"
LangString MainHint ${LANG_SIMPCHINESE} "安装中英文双语版，保留已有设置。"
LangString MainHint ${LANG_ENGLISH} "Install the bilingual app and keep existing settings."
LangString DesktopLink ${LANG_SIMPCHINESE} "创建桌面快捷方式"
LangString DesktopLink ${LANG_ENGLISH} "Create a desktop shortcut"
LangString DesktopHint ${LANG_SIMPCHINESE} "在当前用户桌面上添加快捷方式。"
LangString DesktopHint ${LANG_ENGLISH} "Add a shortcut to your desktop."
LangString WrongOS ${LANG_SIMPCHINESE} "需要 64 位 Windows 10 或更高版本。"
LangString WrongOS ${LANG_ENGLISH} "64-bit Windows 10 or later is required."
LangString InUse ${LANG_SIMPCHINESE} "无法更新程序文件。请在托盘中退出程序，然后重试。"
LangString InUse ${LANG_ENGLISH} "Cannot update the app file. Exit Rako from the tray and retry."
LangString Failed ${LANG_SIMPCHINESE} "安装未完成。请检查安装目录权限和可用空间。"
LangString Failed ${LANG_ENGLISH} "Setup could not finish. Check folder permissions and free space."
LangString Conflict ${LANG_SIMPCHINESE} "目标位置已有未注册的程序。为保留现有文件，安装已停止。"
LangString Conflict ${LANG_ENGLISH} "An unregistered copy already exists in the destination. Setup stopped to protect those files."

Function .onInit
 SetShellVarContext current
 SetRegView 64
 StrCpy $INSTDIR "${DEST}"
 !insertmacro MUI_LANGDLL_DISPLAY
 ${IfNot} ${RunningX64}
 ${OrIfNot} ${AtLeastWin10}
  MessageBox MB_ICONSTOP|MB_OK "$(WrongOS)" /SD IDOK
  Abort
 ${EndIf}
 ReadRegStr $0 HKCU "${REGKEY}" "InstallLocation"
 ${If} $0 != "$INSTDIR"
  ${If} ${FileExists} "$INSTDIR\${APP}"
  ${OrIf} ${FileExists} "$INSTDIR\${UNEXE}"
   MessageBox MB_ICONSTOP|MB_OK "$(Conflict)" /SD IDOK
   Abort
  ${EndIf}
 ${EndIf}
FunctionEnd

Function un.onInit
 SetShellVarContext current
 SetRegView 64
 ReadRegStr $0 HKCU "${REGKEY}" "InstallLocation"
 ${If} $0 != "$INSTDIR"
 ${OrIf} $INSTDIR != "${DEST}"
  Abort
 ${EndIf}
 !insertmacro MUI_UNGETLANGUAGE
FunctionEnd

Section "$(Main)" SEC_MAIN
 SectionIn RO
 ClearErrors
 SetOutPath "$INSTDIR"
 IfErrors failed
 SetOverwrite on
 !ifdef TESTROOT
  CreateDirectory "${START}"
  CreateDirectory "${DESK}"
 !endif
 ClearErrors
 File "..\release\${APP}"
 IfErrors failed
 WriteUninstaller "$INSTDIR\${UNEXE}"
 IfErrors failed
 CreateShortcut "${START}\${LINK}" "$INSTDIR\${APP}" "" "$INSTDIR\${APP}" 0
 WriteRegStr HKCU "${REGKEY}" "DisplayName" "${PRODUCT}"
 WriteRegStr HKCU "${REGKEY}" "DisplayVersion" "${VERSION}"
 WriteRegStr HKCU "${REGKEY}" "Publisher" "Rako"
 WriteRegStr HKCU "${REGKEY}" "InstallLocation" "$INSTDIR"
 WriteRegStr HKCU "${REGKEY}" "DisplayIcon" '"$INSTDIR\${APP}",0'
 WriteRegStr HKCU "${REGKEY}" "UninstallString" '"$INSTDIR\${UNEXE}"'
 WriteRegStr HKCU "${REGKEY}" "QuietUninstallString" '"$INSTDIR\${UNEXE}" /S'
 WriteRegDWORD HKCU "${REGKEY}" "NoModify" 1
 WriteRegDWORD HKCU "${REGKEY}" "NoRepair" 1
 IfErrors failed
 ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
 WriteRegDWORD HKCU "${REGKEY}" "EstimatedSize" $0
 IfErrors failed finished
 failed:
 MessageBox MB_OK|MB_ICONSTOP "$(Failed)" /SD IDOK
 Abort
 finished:
SectionEnd

Section /o "$(DesktopLink)" SEC_DESKTOP
 IfFileExists "${DESK}\${LINK}" done
 ClearErrors
 CreateShortcut "${DESK}\${LINK}" "$INSTDIR\${APP}" "" "$INSTDIR\${APP}" 0
 IfErrors done
 WriteRegDWORD HKCU "${REGKEY}" "DesktopLink" 1
 done:
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
 !insertmacro MUI_DESCRIPTION_TEXT ${SEC_MAIN} "$(MainHint)"
 !insertmacro MUI_DESCRIPTION_TEXT ${SEC_DESKTOP} "$(DesktopHint)"
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
 retry:
 ClearErrors
 Delete "$INSTDIR\${APP}"
 ${If} ${Errors}
  MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(InUse)" /SD IDCANCEL IDRETRY retry
  Abort
 ${EndIf}
 ReadRegDWORD $0 HKCU "${REGKEY}" "DesktopLink"
 ${If} $0 == 1
  Delete "${DESK}\${LINK}"
 ${EndIf}
 Delete "${START}\${LINK}"
 !ifndef TESTROOT
  ReadRegStr $0 HKCU "${RUNKEY}" "${RUNNAME}"
  ${If} $0 == '"$INSTDIR\${APP}" /login'
   DeleteRegValue HKCU "${RUNKEY}" "${RUNNAME}"
  ${EndIf}
 !endif
 DeleteRegKey HKCU "${REGKEY}"
 Delete "$INSTDIR\${UNEXE}"
 ; Non-recursive by design. Rako.rako and any other user files survive.
 RMDir "$INSTDIR"
SectionEnd

