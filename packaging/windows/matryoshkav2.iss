; Inno Setup 6 script for the Windows installer. Built by scripts\deploy-windows.ps1:
;   ISCC.exe /DAppVersion=0.5.0 /DSourceDir=<deploy-win64> /DOutputDir=<dist> /DRepoDir=<repo> matryoshkav2.iss
;
; Installs per user by default (no admin rights; "for all users" can be chosen).
; The data folder %LOCALAPPDATA%\MatryoshkaV2 is never touched: it holds the
; user's library, scan folders and settings, shared with the portable ZIP.

#ifndef AppVersion
  #error Define AppVersion, SourceDir, OutputDir and RepoDir on the command line
#endif

[Setup]
; Never change the AppId: updates find the existing installation by it.
AppId={{A81A11EC-8E32-4846-ABF0-5F9EA74BCD3D}
AppName=MatryoshkaV2
AppVersion={#AppVersion}
AppVerName=MatryoshkaV2 {#AppVersion}
AppPublisher=CrucifyTheMadness
AppPublisherURL=https://github.com/crucifythemadness
AppComments=Movie library and media center
DefaultDirName={autopf}\MatryoshkaV2
DefaultGroupName=MatryoshkaV2
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
LicenseFile={#SourceDir}\LICENSE.txt
OutputDir={#OutputDir}
OutputBaseFilename=MatryoshkaV2-{#AppVersion}-setup
SetupIconFile={#RepoDir}\resources\app.ico
UninstallDisplayIcon={app}\MatryoshkaV2.exe
UninstallDisplayName=MatryoshkaV2 {#AppVersion}
VersionInfoVersion={#AppVersion}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "german"; MessagesFile: "compiler:Languages\German.isl"

[Tasks]
; Two independent desktop shortcuts: the user picks one, both or none. The
; task name "desktopicon" stays, so an update keeps the earlier choice.
Name: "desktopicon"; Description: "{cm:DesktopIconApp}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "desktopiconmc"; Description: "{cm:DesktopIconMediaCenter}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "mediacenterkey"; Description: "{cm:MediaCenterKey}"; GroupDescription: "{cm:AdditionalIcons}"

[CustomMessages]
english.MediaCenterKey=Start menu entry "MatryoshkaV2 Media Center" with the shortcut key Ctrl+Shift+F9 (for a remote control)
german.MediaCenterKey=Startmenü-Eintrag "MatryoshkaV2 Media Center" mit der Tastenkombination Strg+Umschalt+F9 (für eine Fernbedienung)
english.DesktopIconApp=Desktop shortcut "MatryoshkaV2" (starts in the mode chosen in the settings)
german.DesktopIconApp=Desktop-Verknüpfung "MatryoshkaV2" (startet im Modus aus den Einstellungen)
english.DesktopIconMediaCenter=Desktop shortcut "MatryoshkaV2 Media Center" (Media Center, full screen)
german.DesktopIconMediaCenter=Desktop-Verknüpfung "MatryoshkaV2 Media Center" (Media Center, Vollbild)

[InstallDelete]
; Qt modules of an older version must not linger next to the new ones.
Type: filesandordirs; Name: "{app}\qml"
Type: filesandordirs; Name: "{app}\MatryoshkaV2"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\MatryoshkaV2"; Filename: "{app}\MatryoshkaV2.exe"
Name: "{autoprograms}\MatryoshkaV2 User Guide"; Filename: "{app}\MatryoshkaV2-User-Guide.pdf"
Name: "{autodesktop}\MatryoshkaV2"; Filename: "{app}\MatryoshkaV2.exe"; Tasks: desktopicon
; No hotkey here: the Start menu entry has it, and two shortcuts with the same
; key would compete.
Name: "{autodesktop}\MatryoshkaV2 Media Center"; Filename: "{app}\MatryoshkaV2.exe"; Parameters: "--mediacenter"; Comment: "MatryoshkaV2 in the Media Center, full screen"; Tasks: desktopiconmc
; Windows runs a Start menu shortcut's hotkey from any program, so a FLIRC
; remote button taught Ctrl+Shift+F9 starts MatryoshkaV2 (or brings it to the
; front: single instance) in the Media Center.
Name: "{autoprograms}\MatryoshkaV2 Media Center"; Filename: "{app}\MatryoshkaV2.exe"; Parameters: "--mediacenter"; HotKey: ctrl+shift+f9; Comment: "MatryoshkaV2 in the Media Center, full screen"; Tasks: mediacenterkey

[Run]
Filename: "{app}\MatryoshkaV2.exe"; Description: "{cm:LaunchProgram,MatryoshkaV2}"; Flags: nowait postinstall skipifsilent

[Messages]
english.FinishedRestartLabel=Windows picks up the shortcut key Ctrl+Shift+F9 for the remote control only after a restart. Would you like to restart the computer now?
german.FinishedRestartLabel=Windows übernimmt die Tastenkombination Strg+Umschalt+F9 für die Fernbedienung erst nach einem Neustart. Möchten Sie den Computer jetzt neu starten?

[Code]
// The Start menu hotkey (remote control) works only after Windows restarts,
// so the last page offers a restart when that entry was installed. Never in a
// silent install (it would reboot without asking), and "No" is preselected.
function NeedRestart(): Boolean;
begin
  Result := WizardIsTaskSelected('mediacenterkey') and not WizardSilent();
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if (CurPageID = wpFinished) and WizardForm.NoRadio.Visible then
    WizardForm.NoRadio.Checked := True;
end;
