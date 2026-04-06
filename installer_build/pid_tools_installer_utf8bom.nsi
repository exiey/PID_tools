Unicode True
!include "MUI2.nsh"
!define APP_NAME "PID调参助手"
!define APP_EXE "PID_tools.exe"
!define APP_DIR "D:\\code\\qt_code\\PID_tools\\installer_build\\nsis_app"
!define OUT_FILE "C:\\Users\\13161\\Desktop\\PID调参助手安装包_NSIS.exe"
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\PIDTools"

Name "${APP_NAME}"
OutFile "${OUT_FILE}"
InstallDir "$LOCALAPPDATA\PID_tools"
InstallDirRegKey HKCU "${UNINST_KEY}" "InstallLocation"
RequestExecutionLevel user
BrandingText "PID tools installer"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "SimpChinese"

Section "Install"
  SetOutPath "$INSTDIR"
  File /r "${APP_DIR}\*"

  CreateDirectory "$SMPROGRAMS\PID调参助手"
  CreateShortcut "$DESKTOP\PID调参助手.lnk" "$INSTDIR\${APP_EXE}"
  CreateShortcut "$SMPROGRAMS\PID调参助手\PID调参助手.lnk" "$INSTDIR\${APP_EXE}"
  CreateShortcut "$SMPROGRAMS\PID调参助手\卸载 PID调参助手.lnk" "$INSTDIR\Uninstall.exe"

  WriteRegStr HKCU "${UNINST_KEY}" "DisplayName" "PID调参助手"
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayIcon" "$INSTDIR\${APP_EXE}"
  WriteRegStr HKCU "${UNINST_KEY}" "UninstallString" "$INSTDIR\Uninstall.exe"
  WriteRegStr HKCU "${UNINST_KEY}" "QuietUninstallString" "$INSTDIR\Uninstall.exe /S"
  WriteRegStr HKCU "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINST_KEY}" "Publisher" "OpenAI Codex"
  WriteRegDWORD HKCU "${UNINST_KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINST_KEY}" "NoRepair" 1

  WriteUninstaller "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Uninstall"
  Delete "$DESKTOP\PID调参助手.lnk"
  Delete "$SMPROGRAMS\PID调参助手\PID调参助手.lnk"
  Delete "$SMPROGRAMS\PID调参助手\卸载 PID调参助手.lnk"
  RMDir "$SMPROGRAMS\PID调参助手"

  Delete "$INSTDIR\Uninstall.exe"
  RMDir /r "$INSTDIR\imageformats"
  RMDir /r "$INSTDIR\networkinformation"
  RMDir /r "$INSTDIR\platforms"
  RMDir /r "$INSTDIR\styles"
  RMDir /r "$INSTDIR\tls"
  Delete "$INSTDIR\libgcc_s_seh-1.dll"
  Delete "$INSTDIR\libstdc++-6.dll"
  Delete "$INSTDIR\libwinpthread-1.dll"
  Delete "$INSTDIR\opengl32sw.dll"
  Delete "$INSTDIR\PID_tools.exe"
  Delete "$INSTDIR\qt.conf"
  Delete "$INSTDIR\Qt6Charts.dll"
  Delete "$INSTDIR\Qt6Core.dll"
  Delete "$INSTDIR\Qt6Gui.dll"
  Delete "$INSTDIR\Qt6Network.dll"
  Delete "$INSTDIR\Qt6OpenGL.dll"
  Delete "$INSTDIR\Qt6OpenGLWidgets.dll"
  Delete "$INSTDIR\Qt6SerialPort.dll"
  Delete "$INSTDIR\Qt6Widgets.dll"
  Delete "$INSTDIR\uninstall.cmd"
  RMDir "$INSTDIR"

  DeleteRegKey HKCU "${UNINST_KEY}"
SectionEnd
