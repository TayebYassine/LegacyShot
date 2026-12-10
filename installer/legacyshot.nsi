; LegacyShot installer. Works on Windows 95 and newer (ANSI build).
; Build it with scripts/ship.sh. Do not use Unicode here.

Unicode false

!ifndef VERSION
  !error "VERSION is not set"
!endif
!ifndef SUFFIX
  !error "SUFFIX is not set"
!endif
!ifndef SOURCE
  !error "SOURCE is not set"
!endif
!ifndef OUT
  !error "OUT is not set"
!endif

Name "LegacyShot"
Caption "LegacyShot ${VERSION} Setup"
OutFile "${OUT}"
InstallDir "$PROGRAMFILES\LegacyShot"
InstallDirRegKey HKCU "Software\LegacyShot" "InstallDir"
RequestExecutionLevel user
SetCompressor /SOLID lzma
ShowInstDetails show
ShowUninstDetails show
BrandingText "LegacyShot"

VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "LegacyShot"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "LegacyShot Setup"
VIAddVersionKey "LegalCopyright" ""

Page directory
Page instfiles

UninstPage uninstConfirm
UninstPage instfiles

; Ask a running copy to close before the files are replaced.
Function .onInit
    IfFileExists "$INSTDIR\LegacyShot.exe" 0 done
    ExecWait '"$INSTDIR\LegacyShot.exe" /quit'
    Sleep 500
done:
FunctionEnd

Section "LegacyShot" SEC_MAIN
    SectionIn RO
    SetShellVarContext current
    SetOutPath "$INSTDIR"
    File "/oname=LegacyShot.exe" "${SOURCE}"
    WriteUninstaller "$INSTDIR\uninstall.exe"
    WriteRegStr HKCU "Software\LegacyShot" "InstallDir" "$INSTDIR"

    CreateDirectory "$SMPROGRAMS\LegacyShot"
    CreateShortCut "$SMPROGRAMS\LegacyShot\LegacyShot.lnk" "$INSTDIR\LegacyShot.exe"
    CreateShortCut "$SMPROGRAMS\LegacyShot\Uninstall LegacyShot.lnk" "$INSTDIR\uninstall.exe"

    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LegacyShot" "DisplayName" "LegacyShot"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LegacyShot" "DisplayVersion" "${VERSION}"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LegacyShot" "Publisher" "LegacyShot"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LegacyShot" "DisplayIcon" "$INSTDIR\LegacyShot.exe"
    WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LegacyShot" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LegacyShot" "NoModify" 1
    WriteRegDWORD HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LegacyShot" "NoRepair" 1
SectionEnd

Section "Uninstall"
    SetShellVarContext current

    ; Close the app, then remove its files.
    ExecWait '"$INSTDIR\LegacyShot.exe" /quit'
    StrCpy $0 0
    Sleep 500
retry:
    Delete "$INSTDIR\LegacyShot.exe"
    IfFileExists "$INSTDIR\LegacyShot.exe" 0 closed
    Sleep 500
    IntOp $0 $0 + 1
    IntCmp $0 10 closed
    Goto retry
closed:
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"

    Delete "$SMPROGRAMS\LegacyShot\LegacyShot.lnk"
    Delete "$SMPROGRAMS\LegacyShot\Uninstall LegacyShot.lnk"
    RMDir "$SMPROGRAMS\LegacyShot"

    ; Autostart entry and all settings.
    DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "LegacyShot"
    DeleteRegKey HKCU "Software\LegacyShot"
    DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\LegacyShot"
SectionEnd

Function .onInstSuccess
    IfSilent done
    MessageBox MB_YESNO "LegacyShot is installed. Start it now?" IDNO done
    Exec '"$INSTDIR\LegacyShot.exe"'
done:
FunctionEnd
