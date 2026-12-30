[Setup]
AppId=Arkabotics.GCS01.{#Edition}
AppName=NETRA - 1 ({#Edition})
AppVersion={#Version}
AppPublisher=Arkabotics
DefaultDirName={localappdata}\Programs\NETRA - 1 ({#Edition})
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
Name: "{userprograms}\NETRA - 1 ({#Edition})"; Filename: "{app}\gcs.exe"; WorkingDir: "{app}"
Name: "{userdesktop}\NETRA - 1 ({#Edition})"; Filename: "{app}\gcs.exe"; WorkingDir: "{app}"; Tasks: desktopicon
