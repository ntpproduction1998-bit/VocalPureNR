[Setup]
AppName=VocalPure NR
AppVersion=1.0.0
AppPublisher=Nguyen Phong Audio
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DefaultGroupName=VocalPure NR
OutputDir=..\dist
OutputBaseFilename=VocalPureNR_Setup_v1.0.0_Win64
Compression=lzma2
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin

[Files]
Source: "..\build\VocalPureNR_artefacts\Release\VST3\VocalPure NR.vst3\*"; DestDir: "{commoncf64}\VST3\VocalPure NR.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Uninstall VocalPure NR"; Filename: "{uninstallexe}"