; Windows installer (Inno Setup 6.7): packs the runnable folder that
; `cmake --install` makes, see docs/windows.md.
;
;   iscc /DVersion=0.1.0-dev.1 platform\windows\installer.iss
;       -> dist\musica-0.1.0-dev.1-windows-x64-setup.exe
;
; /DSource=<folder> packs another folder than dist\musica.
#ifndef Version
  #error Give the version: iscc /DVersion=0.1.0-dev.1 installer.iss
#endif
#ifndef Source
  #define Source "..\..\dist\musica"
#endif

[Setup]
; Never change the AppId: it's how a newer installer finds the Musica to update.
AppId={{6475195B-B6AE-4B34-B65C-32C034D57676}
AppName=Musica
AppVersion={#Version}
AppVerName=Musica {#Version}
AppPublisher=Musica
AppPublisherURL=https://github.com/musica-org/musica
AppSupportURL=https://github.com/musica-org/musica/issues
AppUpdatesURL=https://github.com/musica-org/musica/releases
; The numbers alone: 0.1.0-dev.1 -> 0.1.0
VersionInfoVersion={#Copy(Version, 1, Pos("-", Version + "-") - 1)}
; For the current user, without asking for an administrator:
; %LOCALAPPDATA%\Programs\Musica. The library and settings are in
; %LOCALAPPDATA%\Musica (app/Paths.h); uninstalling leaves them alone.
PrivilegesRequired=lowest
DefaultDirName={autopf}\Musica
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; Qt 6 needs Windows 10 1809.
MinVersion=10.0.17763
SetupIconFile=musica.ico
UninstallDisplayIcon={app}\bin\musica.exe
WizardStyle=modern
Compression=lzma2/max
SolidCompression=yes
OutputDir=..\..\dist
OutputBaseFilename=musica-{#Version}-windows-x64-setup

[Languages]
; The app's languages (i18n/), in Inno Setup's own translations.
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "it"; MessagesFile: "compiler:Languages\Italian.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[InstallDelete]
; When updating, drop the old version's libraries, or the ones a newer Qt no
; longer has would stay behind. Only over an earlier Musica: the folder is the
; user's choice and could hold something else.
Type: filesandordirs; Name: "{app}\bin"; Check: IsUpdate
Type: filesandordirs; Name: "{app}\plugins"; Check: IsUpdate
Type: filesandordirs; Name: "{app}\qml"; Check: IsUpdate

[Files]
Source: "{#Source}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\Musica"; Filename: "{app}\bin\musica.exe"
Name: "{autodesktop}\Musica"; Filename: "{app}\bin\musica.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\bin\musica.exe"; Description: "{cm:LaunchProgram,Musica}"; Flags: nowait postinstall skipifsilent

[Code]
var
  Update: Boolean;

// Remembered before anything is deleted, as bin goes first.
procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssInstall then
    Update := FileExists(ExpandConstant('{app}\bin\musica.exe'));
end;

function IsUpdate: Boolean;
begin
  Result := Update;
end;
