; Instalator Mateo Mic Modeler (Inno Setup 6)
; Instaluje wtyczkę VST3 do C:\Program Files\Common Files\VST3

#define AppName "Mateo Mic Modeler"
#define AppVersion "1.0.0"

[Setup]
AppId={{D0C5AF9F-1C0B-4D6E-95A8-5FADEA34782D}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=Mateo
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
OutputDir=..\dist
OutputBaseFilename=Mateo-Mic-Modeler-Setup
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
Source: "..\build\MateoMicModeler_artefacts\Release\VST3\Mateo Mic Modeler.vst3\*"; \
    DestDir: "{commoncf64}\VST3\Mateo Mic Modeler.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Mateo Mic Modeler.vst3"
