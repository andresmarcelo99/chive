; Instalador de cHive para Windows (Inno Setup 6)
; Se compila desde el workflow: iscc /DSourceDir=<carpeta con chive.exe y las DLL de Qt> chive.iss

#ifndef SourceDir
  #define SourceDir "..\..\dist\cHive-windows"
#endif
#ifndef AppVersion
  #define AppVersion "1.0"
#endif

[Setup]
AppId={{6C1E2B7A-4D3F-4E8B-9A51-21641213C0DE}
AppName=cHive
AppVersion={#AppVersion}
AppPublisher=Marcelo Garcia
AppPublisherURL=https://github.com/andresmarcelo99/chive
DefaultDirName={localappdata}\Programs\cHive
DefaultGroupName=cHive
PrivilegesRequired=lowest
OutputBaseFilename=cHive-setup-windows
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Dirs]
; chive.conf, chive.log y blacklist.txt se crean aquí
Name: "{userdocs}\cHive"

[Icons]
Name: "{group}\cHive Servidor"; Filename: "{app}\Servidor.bat"; WorkingDir: "{userdocs}\cHive"
Name: "{group}\cHive Agente"; Filename: "{app}\Agente.bat"; WorkingDir: "{userdocs}\cHive"
Name: "{group}\Carpeta de datos de cHive"; Filename: "{userdocs}\cHive"
Name: "{group}\Desinstalar cHive"; Filename: "{uninstallexe}"
Name: "{userdesktop}\cHive Servidor"; Filename: "{app}\Servidor.bat"; WorkingDir: "{userdocs}\cHive"; Tasks: desktopicon
Name: "{userdesktop}\cHive Agente"; Filename: "{app}\Agente.bat"; WorkingDir: "{userdocs}\cHive"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Crear accesos directos en el escritorio"
