; Inno Setup 6 script. Build:  ISCC.exe installer\HottieFruttie.iss   (after building the VST3 with CMake, Release)
#define AppName "Hottie Fruttie by U2U"
#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#define VstName "Hottie Fruttie by U2U.vst3"

[Setup]
AppId={{6B2F1B1E-7C4A-4B8E-9D2A-5A7F0C3E8A11}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=U2U
; Default target is the standard VST3 folder; the user may pick another folder on the directory page.
DefaultDirName={commoncf64}\VST3
DisableDirPage=no
AppendDefaultDirName=no
DirExistsWarning=no
UsePreviousAppDir=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; keep the uninstaller OUT of the VST3 folder so hosts never scan it
UninstallFilesDir={commonpf64}\U2U\Hottie Fruttie by U2U
UninstallDisplayName={#AppName}
UninstallDisplayIcon={uninstallexe}
OutputDir=..\dist
OutputBaseFilename=HottieFruttie-{#AppVersion}-Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
SetupLogging=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[Files]
Source: "..\build\HottieFruttie_artefacts\Release\VST3\{#VstName}\*"; DestDir: "{app}\{#VstName}"; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "..\Presets\*"; DestDir: "{userappdata}\U2U\HottieFruttie\Presets"; Flags: recursesubdirs createallsubdirs onlyifdoesntexist
Source: "..\THIRD_PARTY_LICENSES.txt"; DestDir: "{commonpf64}\U2U\Hottie Fruttie by U2U"; Flags: ignoreversion

[Code]
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  DataDir: String;
begin
  if CurUninstallStep = usPostUninstall then
  begin
    DataDir := ExpandConstant('{userappdata}\U2U\HottieFruttie');
    if DirExists(DataDir) and (not UninstallSilent) then
      if MsgBox('Also delete your presets and settings?' + #13#10 + DataDir,
                mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES then
      begin
        DelTree(DataDir, True, True, True);
        RemoveDir(ExpandConstant('{userappdata}\U2U'));
      end;
  end;
end;
