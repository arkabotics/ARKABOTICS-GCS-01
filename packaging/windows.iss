[Setup]
AppId=Arkabotics.GCS01
AppName=Arkabotics GCS-01
AppVersion={#Version}
AppPublisher=Arkabotics
DefaultDirName={localappdata}\Programs\Arkabotics GCS-01
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\gcs.exe
SetupIconFile=..\src\app\arkabotics-gcs.ico
OutputBaseFilename={#PackageName}-setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked
[Files]
Source: "{#Payload}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
[Icons]
Name: "{userprograms}\Arkabotics GCS-01"; Filename: "{app}\gcs.exe"; WorkingDir: "{app}"
Name: "{userdesktop}\Arkabotics GCS-01"; Filename: "{app}\gcs.exe"; WorkingDir: "{app}"; Tasks: desktopicon
