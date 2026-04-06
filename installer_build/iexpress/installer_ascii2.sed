[Version]
Class=IEXPRESS
SEDVersion=3
[Options]
PackagePurpose=InstallApp
ShowInstallProgramWindow=1
HideExtractAnimation=1
UseLongFileName=1
InsideCompressed=0
CAB_FixedSize=0
CAB_ResvCodeSigning=0
RebootMode=N
InstallPrompt=%InstallPrompt%
DisplayLicense=%DisplayLicense%
FinishMessage=%FinishMessage%
TargetName=%TargetName%
FriendlyName=%FriendlyName%
AppLaunched=%AppLaunched%
PostInstallCmd=%PostInstallCmd%
AdminQuietInstCmd=%AdminQuietInstCmd%
UserQuietInstCmd=%UserQuietInstCmd%
SourceFiles=SourceFiles
VersionInfo=VersionSection
[VersionSection]
FileDescription=Installer for PID tools
LegalCopyright=
CompanyName=
FileVersion=1.0.0.0
InternalName=PID_tools_setup
OriginalFilename=PID_tools_setup.exe
ProductName=PID tools setup
ProductVersion=1.0.0.0
[Strings]
InstallPrompt=
DisplayLicense=
FinishMessage=PID tools installation completed.
TargetName=C:\Users\13161\Desktop\PID_tools_setup.exe
FriendlyName=PID tools setup
AppLaunched=cmd.exe /d /s /c ""install.cmd""
PostInstallCmd=<None>
AdminQuietInstCmd=cmd.exe /d /s /c ""install.cmd""
UserQuietInstCmd=cmd.exe /d /s /c ""install.cmd""
FILE0=install.cmd
FILE1=payload.7z
FILE2=7z.exe
FILE3=7z.dll
[SourceFiles]
SourceFiles0=D:\code\qt_code\PID_tools\installer_build\iexpress\
[SourceFiles0]
%FILE0%=
%FILE1%=
%FILE2%=
%FILE3%=