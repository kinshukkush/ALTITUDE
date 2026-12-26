; The Windows installer, made with Inno Setup 6. Started from package.ps1, which passes the version and folders.
; The game is larger than one installer file may be, so the data sits in .bin files next to setup.exe. Keep them together.
#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
[Setup]
AppId={{6E0B8A52-6C1B-4F0D-9B7E-A17170DE0001}
AppName=ALTITUDE
AppVersion={#AppVersion}
DefaultDirName={autopf}\ALTITUDE
DefaultGroupName=ALTITUDE
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.19045
OutputDir={#OutDir}
OutputBaseFilename={#OutName}
SetupIconFile=..\..\Build\Windows\Application.ico
UninstallDisplayIcon={app}\ALTITUDE.exe
WizardStyle=modern
Compression=lzma2/fast
SolidCompression=no
DiskSpanning=yes
DiskSliceSize=2000000000
[Tasks]
Name: "desktopicon"; Description: "Put a shortcut on the desktop"; Flags: unchecked
[Files]
Source: "{#GameDir}\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion
[Icons]
Name: "{group}\ALTITUDE"; Filename: "{app}\ALTITUDE.exe"
Name: "{autodesktop}\ALTITUDE"; Filename: "{app}\ALTITUDE.exe"; Tasks: desktopicon
[Run]
Filename: "{app}\Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe"; Parameters: "/quiet /norestart"; StatusMsg: "Installing what the game needs..."; Flags: skipifdoesntexist shellexec waituntilterminated; Verb: runas
Filename: "{app}\ALTITUDE.exe"; Description: "Fly now"; Flags: nowait postinstall skipifsilent
