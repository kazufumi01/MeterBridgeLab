; Meter Bridge Lab — Windows インストーラー（Inno Setup 6）
; GitHub Actions から:  iscc /DMyAppVersion=1.0.0 /DArtDir=..\..\build\MeterBridge_artefacts\Release packaging\win\installer.iss
; 出力: dist\MeterBridgeLab-<ver>-win64.exe （コード署名なし）

#ifndef MyAppVersion
  #define MyAppVersion "1.0.0"
#endif
#ifndef ArtDir
  #define ArtDir "..\..\build\MeterBridge_artefacts\Release"
#endif
#define MyAppName "Meter Bridge Lab"

[Setup]
AppId={{7C2A9B40-5E81-4D6F-A318-4D6574657242}
AppName=Meter Bridge Lab
AppVersion={#MyAppVersion}
AppPublisher=JPK (by Johan Plus Kei)
AppPublisherURL=https://kazufumi01.github.io/
DefaultDirName={autopf}\JPK\MeterBridgeLab
DefaultGroupName=JPK
DisableProgramGroupPage=yes
LicenseFile=license-win.txt
OutputDir=..\..\dist
OutputBaseFilename=MeterBridgeLab-{#MyAppVersion}-win64
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=Meter Bridge Lab

[Languages]
Name: "ja"; MessagesFile: "compiler:Languages\Japanese.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "full";   Description: "Full / すべて"
Name: "custom"; Description: "Custom / カスタム"; Flags: iscustom

[Components]
Name: "vst3";       Description: "VST3 plug-in (Live / Cubase / Studio One / FL Studio …)"; Types: full custom
Name: "standalone"; Description: "Standalone app / DAWなしで試せるアプリ";                  Types: full

[Files]
Source: "{#ArtDir}\VST3\{#MyAppName}.vst3\*"; DestDir: "{commoncf64}\VST3\{#MyAppName}.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#ArtDir}\Standalone\{#MyAppName}.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{group}\Meter Bridge Lab"; Filename: "{app}\{#MyAppName}.exe"; Components: standalone
Name: "{group}\Uninstall Meter Bridge Lab"; Filename: "{uninstallexe}"

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\{#MyAppName}.vst3"
