; Instalator Mateo Reverb Pro (Inno Setup 6)
; Instaluje wtyczkę VST3 do C:\Program Files\Common Files\VST3

#define AppName "Mateo Reverb Pro"
#define AppVersion "1.0.0"

[Setup]
AppId={{03385893-B1F5-406E-8996-8727C182FF4E}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=Mateo
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
OutputDir=..\dist
OutputBaseFilename=Mateo-Reverb-Pro-Setup
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
UninstallDisplayName={#AppName}
WizardStyle=modern

[Languages]
Name: "polish"; MessagesFile: "compiler:Languages\Polish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\build\MateoReverbPro_artefacts\Release\VST3\Mateo Reverb Pro.vst3\*"; \
    DestDir: "{commoncf64}\VST3\Mateo Reverb Pro.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Mateo Reverb Pro.vst3"
