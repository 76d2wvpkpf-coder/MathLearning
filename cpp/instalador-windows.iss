; Instalador para Windows (Inno Setup 6). Instala so para quem o corre, sem pedir administrador,
; e cria os atalhos no ambiente de trabalho e no menu Iniciar.
;   ISCC.exe /DDist=<pasta com o programa> cpp\instalador-windows.iss
[Setup]
AppId={{7E2B3C91-5D4A-4F0B-9C6E-2A8D1F4B7E35}
AppName=MathLearning
AppVersion=0.1
AppPublisher=Jean Abreu
DefaultDirName={autopf}\MathLearning
DisableProgramGroupPage=yes
DisableDirPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
SetupIconFile=app\MathLearning.ico
UninstallDisplayIcon={app}\mathlearning.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
OutputDir=..
OutputBaseFilename=MathLearning-Cpp-windows-instalar

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "pt"; MessagesFile: "compiler:Languages\Portuguese.isl"
Name: "ptbr"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#Dist}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\MathLearning"; Filename: "{app}\mathlearning.exe"
Name: "{autodesktop}\MathLearning"; Filename: "{app}\mathlearning.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\mathlearning.exe"; Description: "{cm:LaunchProgram,MathLearning}"; Flags: nowait postinstall skipifsilent
