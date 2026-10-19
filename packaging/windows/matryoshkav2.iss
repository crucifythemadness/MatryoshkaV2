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
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[InstallDelete]
; Qt modules of an older version must not linger next to the new ones.
Type: filesandordirs; Name: "{app}\qml"
Type: filesandordirs; Name: "{app}\MatryoshkaV2"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\MatryoshkaV2"; Filename: "{app}\MatryoshkaV2.exe"
Name: "{autodesktop}\MatryoshkaV2"; Filename: "{app}\MatryoshkaV2.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\MatryoshkaV2.exe"; Description: "{cm:LaunchProgram,MatryoshkaV2}"; Flags: nowait postinstall skipifsilent
