; Orbit Browser NSIS Installer
; Requires NSIS 3.x — compile with: makensis setup.nsi

!define APP_NAME      "Orbit Browser"
!define APP_EXE       "orbit_browser.exe"
!define APP_UPDATER   "orbit_updater.exe"
!define APP_VERSION   "0.1.0"
!define PUBLISHER     "Orbit"
!define INSTALL_DIR   "$PROGRAMFILES64\Orbit Browser"
!define REG_KEY       "Software\Microsoft\Windows\CurrentVersion\Uninstall\OrbitBrowser"
!define MUI_ICON      "..\img\browser-icon.ico"
!define MUI_UNICON    "..\img\browser-icon.ico"

Name "${APP_NAME}"
OutFile "OrbitBrowserSetup-${APP_VERSION}.exe"
InstallDir "${INSTALL_DIR}"
InstallDirRegKey HKLM "${REG_KEY}" "InstallLocation"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
Unicode True

!include "MUI2.nsh"
!include "LogicLib.nsh"

; Pages
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

; ── Install section ──────────────────────────────────────────────────────────
Section "Orbit Browser" SecMain

  SectionIn RO  ; Required

  SetOutPath "$INSTDIR"

  ; Main executables
  File "..\build\${APP_EXE}"
  File "..\build\${APP_UPDATER}"

  ; CEF core DLLs
  File "..\build\libcef.dll"
  File "..\build\chrome_elf.dll"
  File "..\build\D3Dcompiler_47.dll"
  File "..\build\libEGL.dll"
  File "..\build\libGLESv2.dll"
  File "..\build\vk_swiftshader.dll"
  File "..\build\vulkan-1.dll"
  File /nonfatal "..\build\dxcompiler.dll"
  File /nonfatal "..\build\dxil.dll"

  ; CEF resource data files
  File "..\build\icudtl.dat"
  File "..\build\v8_context_snapshot.bin"
  File "..\build\chrome_100_percent.pak"
  File "..\build\chrome_200_percent.pak"
  File "..\build\resources.pak"
  File /nonfatal "..\build\snapshot_blob.bin"
  File /nonfatal "..\build\vk_swiftshader_icd.json"

  ; CEF locales folder
  File /nonfatal /r "..\build\locales"

  ; New tab page
  File /nonfatal "..\build\newtab.html"

  ; Qt DLLs
  File "..\build\Qt6Core.dll"
  File "..\build\Qt6Gui.dll"
  File "..\build\Qt6Widgets.dll"
  File "..\build\Qt6Network.dll"
  File "..\build\Qt6Svg.dll"
  File /nonfatal "..\build\Qt6SvgWidgets.dll"

  ; MinGW runtime DLLs
  File "..\build\libstdc++-6.dll"
  File "..\build\libgcc_s_seh-1.dll"
  File "..\build\libwinpthread-1.dll"

  ; Qt platform plugin
  SetOutPath "$INSTDIR\platforms"
  File /nonfatal "..\build\platforms\qwindows.dll"

  ; Qt icon engine + image format plugins
  SetOutPath "$INSTDIR\iconengines"
  File /nonfatal "..\build\iconengines\qsvgicon.dll"

  SetOutPath "$INSTDIR\imageformats"
  File /nonfatal "..\build\imageformats\qsvg.dll"
  File /nonfatal "..\build\imageformats\qpng.dll"
  File /nonfatal "..\build\imageformats\qjpeg.dll"
  File /nonfatal "..\build\imageformats\qico.dll"

  SetOutPath "$INSTDIR"

  ; Write registry entries for Add/Remove Programs
  WriteRegStr   HKLM "${REG_KEY}" "DisplayName"      "${APP_NAME}"
  WriteRegStr   HKLM "${REG_KEY}" "DisplayVersion"   "${APP_VERSION}"
  WriteRegStr   HKLM "${REG_KEY}" "Publisher"        "${PUBLISHER}"
  WriteRegStr   HKLM "${REG_KEY}" "InstallLocation"  "$INSTDIR"
  WriteRegStr   HKLM "${REG_KEY}" "UninstallString"  '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKLM "${REG_KEY}" "NoModify"         1
  WriteRegDWORD HKLM "${REG_KEY}" "NoRepair"         1

  ; Create uninstaller
  WriteUninstaller "$INSTDIR\Uninstall.exe"

  ; Start Menu shortcut
  CreateDirectory "$SMPROGRAMS\${APP_NAME}"
  CreateShortcut "$SMPROGRAMS\${APP_NAME}\${APP_NAME}.lnk" \
                 "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0
  CreateShortcut "$SMPROGRAMS\${APP_NAME}\Uninstall.lnk" \
                 "$INSTDIR\Uninstall.exe"

  ; Desktop shortcut
  CreateShortcut "$DESKTOP\${APP_NAME}.lnk" \
                 "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0

SectionEnd

; ── Uninstall section ─────────────────────────────────────────────────────────
Section "Uninstall"

  ; Kill running browser before removing files
  ExecWait 'taskkill /F /IM "${APP_EXE}"' $0

  ; Remove subdirectories
  RMDir /r "$INSTDIR\locales"
  RMDir /r "$INSTDIR\platforms"
  RMDir /r "$INSTDIR\iconengines"
  RMDir /r "$INSTDIR\imageformats"

  ; Remove all installed files
  Delete "$INSTDIR\${APP_EXE}"
  Delete "$INSTDIR\${APP_UPDATER}"
  Delete "$INSTDIR\Uninstall.exe"
  Delete "$INSTDIR\*.dll"
  Delete "$INSTDIR\*.dat"
  Delete "$INSTDIR\*.bin"
  Delete "$INSTDIR\*.pak"
  Delete "$INSTDIR\*.json"
  Delete "$INSTDIR\newtab.html"

  RMDir "$INSTDIR"

  ; Remove shortcuts
  Delete "$SMPROGRAMS\${APP_NAME}\${APP_NAME}.lnk"
  Delete "$SMPROGRAMS\${APP_NAME}\Uninstall.lnk"
  RMDir  "$SMPROGRAMS\${APP_NAME}"
  Delete "$DESKTOP\${APP_NAME}.lnk"

  ; Remove registry key
  DeleteRegKey HKLM "${REG_KEY}"

SectionEnd
