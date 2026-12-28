; The Windows installer of Vaskikas, for Inno Setup 6.7 or newer:
;   iscc /DVersion=0.1.0 installer\Vaskikas.iss
; It takes the folder Vaskikas-<version>-Windows that the build puts together (.github/workflows/build.yml), lays its parts
; where FL Studio, other music programs and Windows look for them, and can take them away again. It needs an administrator,
; because all those places belong to one; whoever can't be one uses the zip. installer/test.ps1 tries it out.

#ifndef Version
  #error Say which version it is: iscc /DVersion=0.1.0 installer\Vaskikas.iss
#endif
#define Package "..\Vaskikas-" + Version + "-Windows"
; As many FL Studios as one computer may have side by side
#define Slots 8

[Setup]
AppId=Vaskikas
AppName=Vaskikas
AppVersion={#Version}
AppVerName=Vaskikas {#Version}
AppPublisher=Vaskikas
VersionInfoVersion={#Version}
DefaultDirName={autopf}\Vaskikas
DefaultGroupName=Vaskikas
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir=..
OutputBaseFilename=Vaskikas-{#Version}-Windows-Installer
Compression=lzma2/max
SolidCompression=yes
; Nobody's FL Studio is closed for them: there may be a song in it that isn't saved (see AllFree below).
CloseApplications=no
; What it asks: which parts. Nothing else.
DisableWelcomePage=no
DisableDirPage=yes
DisableProgramGroupPage=yes
ShowComponentSizes=no
SetupIconFile=..\Resources\Brand\Vaskikas.ico
UninstallDisplayIcon={uninstallexe}
UninstallDisplayName=Vaskikas
WizardStyle=modern dark hidebevels
WizardBackColor=#003471
WizardImageFile=pictures\side-*.png
WizardSmallImageFile=pictures\corner-*.png
WizardSmallImageBackColor=none

[Messages]
WelcomeLabel1=Vaskikas {#Version}
WelcomeLabel2=Brass, woodwinds and pipe organ: for FL Studio, for every music program that takes VST3 plugins, and as a standalone app.%n%nVaskikas is freeware. Use it for anything, also for music you sell, and give it to anyone. Only do not sell it.%n%nIf FL Studio or another music program is open, save your work and close it before you go on.
WizardSelectComponents=What do you want to install?
SelectComponentsDesc=Whatever suits this computer is ticked already.
SelectComponentsLabel2=In FL Studio, use the plugin that is made for it. Only there does every note keep its own slides, pitch, pan and volume. The VST3 plugin is for all other music programs.
ComponentsDiskSpaceMBLabel=It takes about [mb] MB.
WizardReady=Ready to install
ReadyLabel1=Vaskikas goes into the folders below.
ReadyLabel2a=Click Install to begin, or Back to change something.
FinishedHeadingLabel=Vaskikas is installed
FinishedLabel=In FL Studio, open Options > Manage plugins and click Find installed plugins. Vaskikas is then among the generators.%n%nOther music programs find it when they look for new VST3 plugins.%n%nThe standalone app is in the Start menu.
FinishedLabelNoIcons=In FL Studio, open Options > Manage plugins and click Find installed plugins. Vaskikas is then among the generators.%n%nOther music programs find it when they look for new VST3 plugins.
ClickFinish=Click Finish to close this window.
ConfirmUninstall=Remove %1 from this computer?%n%nYour own presets, packs and favourites stay in Documents\Vaskikas.
UninstalledAll=%1 is removed. Your own presets, packs and favourites are still in Documents\Vaskikas.

[Types]
Name: "all"; Description: "Everything"
Name: "own"; Description: "Own choice"; Flags: iscustom

[Components]
#define i 0
#sub FLComponent
Name: "fl{#i}"; Description: "Plugin for {code:FLName|{#i}}"; Types: all; Check: HasFL({#i})
#endsub
#for {i = 1; i <= Slots; i++} FLComponent
Name: "flother"; Description: "Plugin for an FL Studio in another folder"
Name: "vst3"; Description: "VST3 plugin for other music programs"; Types: all
Name: "app"; Description: "Standalone app, which needs no other program"; Types: all

[Files]
#sub FLFile
Source: "{#Package}\FL Studio\Vaskikas\Vaskikas_x64.dll"; DestDir: "{code:FLFolder|{#i}}"; Components: {#i > 0 ? "fl" + Str(i) : "flother"}; Flags: ignoreversion
#endsub
#for {i = 0; i <= Slots; i++} FLFile
Source: "{#Package}\VST3\Vaskikas.vst3\*"; DestDir: "{commoncf64}\VST3\Vaskikas.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Package}\Standalone\Vaskikas.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
#define Guide FileExists(AddBackslash(SourcePath) + "..\" + Package + "\Vaskikas Users Guide.pdf")
#if Guide
Source: "{#Package}\Vaskikas Users Guide.pdf"; DestDir: "{app}"; Flags: ignoreversion
#endif
Source: "{#Package}\LICENSE.txt"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Vaskikas"; Filename: "{app}\Vaskikas.exe"; Components: app
#if Guide
Name: "{group}\Vaskikas user's guide"; Filename: "{app}\Vaskikas Users Guide.pdf"
#endif

[Run]
#if Guide
Filename: "{app}\Vaskikas Users Guide.pdf"; Description: "Open the user's guide"; Flags: postinstall shellexec nowait skipifsilent unchecked
#endif
Filename: "{app}\Vaskikas.exe"; Description: "Start the standalone app"; Components: app; Flags: postinstall nowait skipifsilent unchecked

[UninstallDelete]
; Folders that were there before, because somebody had put an older version in by hand
#sub FLFolderGone
Type: dirifempty; Name: "{code:FLFolder|{#i}}"; Components: {#i > 0 ? "fl" + Str(i) : "flother"}
#endsub
#for {i = 0; i <= Slots; i++} FLFolderGone
Type: filesandordirs; Name: "{commoncf64}\VST3\Vaskikas.vst3"; Components: vst3

[Code]
const
  Generators = '\Plugins\Fruity\Generators';                               // where an FL Studio keeps its instruments
  Programs = 'Software\Microsoft\Windows\CurrentVersion\Uninstall';        // the programs Windows knows of

var
  FLStudios: TArrayOfString;                                               // their folders, the newest first
  Searched: Boolean;
  OtherPage: TInputDirWizardPage;

// ---- The FL Studios of this computer ---------------------------------------------------------------------------------

function YearOf(Folder: String): Integer;                                  // 21 was followed by 2024
begin
  Result := StrToIntDef(Copy(Folder, RPos(' ', Folder) + 1, 9), 0);
end;

procedure AddFLStudio(Folder: String);
var
  At, I: Integer;
  Found: TFindRec;
begin
  Folder := RemoveBackslashUnlessRoot(RemoveQuotes(Folder));
  At := GetArrayLength(FLStudios);
  for I := 0 to At - 1 do if PathSame(FLStudios[I], Folder) then Exit;
  if (Folder = '') or (At = {#Slots}) or not DirExists(Folder + Generators) or not FindFirst(Folder + '\FL*.exe', Found) then Exit;
  FindClose(Found);
  SetArrayLength(FLStudios, At + 1);
  while (At > 0) and (YearOf(FLStudios[At - 1]) < YearOf(Folder)) do
  begin
    FLStudios[At] := FLStudios[At - 1];
    At := At - 1;
  end;
  FLStudios[At] := Folder;
end;

procedure LookIn(Folder: String);
var
  Found: TFindRec;
begin
  if not FindFirst(Folder + '\*', Found) then Exit;
  try
    repeat
      if Found.Attributes and FILE_ATTRIBUTE_DIRECTORY <> 0 then AddFLStudio(Folder + '\' + Found.Name);
    until not FindNext(Found);
  finally
    FindClose(Found);
  end;
end;

// The folder of the program in a command such as "D:\FL Studio 2026\FL64.exe" "%1"
function FolderOf(Command: String): String;
begin
  if Copy(Command, 1, 1) = '"' then
  begin
    Delete(Command, 1, 1);
    Command := Copy(Command, 1, Pos('"', Command) - 1);
  end;
  Result := ExtractFileDir(Command);
end;

procedure LookAmongPrograms(Root: Integer);
var
  Keys: TArrayOfString;
  I: Integer;
  S: String;
begin
  if not RegGetSubkeyNames(Root, Programs, Keys) then Exit;
  for I := 0 to GetArrayLength(Keys) - 1 do
    if RegQueryStringValue(Root, Programs + '\' + Keys[I], 'DisplayName', S) and (Pos('FL Studio', S) = 1) then
    begin
      if RegQueryStringValue(Root, Programs + '\' + Keys[I], 'InstallLocation', S) then AddFLStudio(S);
      if RegQueryStringValue(Root, Programs + '\' + Keys[I], 'UninstallString', S) then AddFLStudio(FolderOf(S));
    end;
end;

function HasFL(Slot: Integer): Boolean;
var
  S: String;
begin
  if not Searched then
  begin
    Searched := True;
    LookIn(ExpandConstant('{commonpf64}\Image-Line'));
    LookIn(ExpandConstant('{commonpf32}\Image-Line'));
    LookAmongPrograms(HKLM64);
    LookAmongPrograms(HKLM32);
    LookAmongPrograms(HKCU);
    // and the one that opens when a song is double-clicked
    if RegQueryStringValue(HKCR, '.flp', '', S) and RegQueryStringValue(HKCR, S + '\shell\open\command', '', S) then AddFLStudio(FolderOf(S));
  end;
  Result := Slot <= GetArrayLength(FLStudios);
end;

function FLName(Slot: String): String;
var
  Folder: String;
begin
  if not HasFL(StrToInt(Slot)) then Exit;
  Folder := FLStudios[StrToInt(Slot) - 1];
  Result := ExtractFileName(Folder);
  if (Pos('FL Studio', Result) <> 1) or not PathSame(ExtractFileDir(Folder), ExpandConstant('{commonpf64}\Image-Line')) then Result := 'the FL Studio in ' + Folder;
end;

// Where the plugin goes: into the FL Studio of that number, or into the one the user has shown (0)
function FLFolder(Slot: String): String;
begin
  if Slot = '0' then Result := RemoveBackslashUnlessRoot(OtherPage.Values[0])
  else if HasFL(StrToInt(Slot)) then Result := FLStudios[StrToInt(Slot) - 1];
  Result := Result + Generators + '\Vaskikas';
end;

// ---- What is written where --------------------------------------------------------------------------------------------

function FLChosen(Slot: Integer): Boolean;
begin
  if Slot = 0 then Result := WizardIsComponentSelected('flother')
  else Result := HasFL(Slot) and WizardIsComponentSelected('fl' + IntToStr(Slot));
end;

// The files that a running program holds on to, those of earlier installations as well
function FilesInstalled: String;
var
  I: Integer;
begin
  Result := GetPreviousData('Files', '');
  for I := 0 to {#Slots} do if FLChosen(I) then Result := Result + '|' + FLFolder(IntToStr(I)) + '\Vaskikas_x64.dll';
  if WizardIsComponentSelected('vst3') then Result := Result + '|' + ExpandConstant('{commoncf64}\VST3\Vaskikas.vst3\Contents\x86_64-win\Vaskikas.vst3');
  if WizardIsComponentSelected('app') then Result := Result + '|' + ExpandConstant('{app}\Vaskikas.exe');
end;

procedure RegisterPreviousData(PreviousDataKey: Integer);
var
  Files: TArrayOfString;
  I: Integer;
  Once: String;
begin
  Files := StringSplit(FilesInstalled, ['|'], stExcludeEmpty);
  for I := 0 to GetArrayLength(Files) - 1 do
    if Pos('|' + Files[I] + '|', Once + '|') = 0 then Once := Once + '|' + Files[I];
  SetPreviousData(PreviousDataKey, 'Files', Once);
  if FLChosen(0) then SetPreviousData(PreviousDataKey, 'OtherFLStudio', OtherPage.Values[0]);
end;

function UpdateReadyMemo(Space, NewLine, MemoUserInfoInfo, MemoDirInfo, MemoTypeInfo, MemoComponentsInfo, MemoGroupInfo, MemoTasksInfo: String): String;
var
  I: Integer;
begin
  for I := 0 to {#Slots} do if FLChosen(I) then Result := Result + 'For FL Studio' + NewLine + Space + FLFolder(IntToStr(I)) + NewLine + NewLine;
  if WizardIsComponentSelected('vst3') then Result := Result + 'For other music programs' + NewLine + Space + ExpandConstant('{commoncf64}\VST3\Vaskikas.vst3') + NewLine + NewLine;
  if WizardIsComponentSelected('app') then Result := Result + 'The standalone app, the user''s guide and the licence' else Result := Result + 'The user''s guide and the licence';
  Result := Result + NewLine + Space + ExpandConstant('{app}');
end;

// ---- Files in use ------------------------------------------------------------------------------------------------------

function CreateFile(Name: String; Access, Share, Security, Mode, Flags, Template: LongWord): Integer;
external 'CreateFileW@kernel32.dll stdcall';

function CloseHandle(Handle: Integer): Integer;
external 'CloseHandle@kernel32.dll stdcall';

function InUse(Path: String): Boolean;
var
  Handle: Integer;
begin
  Handle := CreateFile(Path, $40000000, 7, 0, 3, 0, 0);                    // for writing, whatever others do with it, if it is there
  Result := (Handle = -1) and (DLLGetLastError = 32);                      // ERROR_SHARING_VIOLATION
  if Handle <> -1 then CloseHandle(Handle);
end;

// Asks for the program to be closed instead of closing it.
function AllFree(Paths, Done: String): Boolean;
var
  Files: TArrayOfString;
  I: Integer;
begin
  Result := True;
  Files := StringSplit(Paths, ['|'], stExcludeEmpty);
  for I := 0 to GetArrayLength(Files) - 1 do
    while Result and InUse(Files[I]) do
    begin
      Log('In use: ' + Files[I]);
      Result := SuppressibleMsgBox('Vaskikas is open at the moment, in FL Studio, in another music program or as the standalone app. It cannot be ' + Done + ' until that is closed.'#13#10#13#10
                                   'Save your work, close that program and try again.', mbError, MB_RETRYCANCEL, IDCANCEL) = IDRETRY;
    end;
end;

function InitializeUninstall: Boolean;
begin
  Result := AllFree(GetPreviousData('Files', ''), 'removed');
end;

// ---- The pages ----------------------------------------------------------------------------------------------------------

procedure InitializeWizard;
begin
  // The parts are ticked one by one; there is no need for a list of ready-made choices above them.
  WizardForm.TypesCombo.Visible := False;
  WizardForm.ComponentsList.Height := WizardForm.ComponentsList.Height + WizardForm.ComponentsList.Top - WizardForm.TypesCombo.Top;
  WizardForm.ComponentsList.Top := WizardForm.TypesCombo.Top;

  OtherPage := CreateInputDirPage(wpSelectComponents, 'FL Studio in another folder', 'Where is it?', 'Choose the folder that FL Studio itself is in, the one with FL64.exe.', False, '');
  OtherPage.Add('');
  OtherPage.Values[0] := ExpandConstant('{param:FLStudio|' + GetPreviousData('OtherFLStudio', '') + '}');

  if not IsDarkInstallMode then Exit;                                      // (Windows' high-contrast colours stay as they are)
  // Lists and fields have the darker blue that they have in the synth.
  WizardForm.ComponentsList.StyleElements := [seBorder];
  WizardForm.ComponentsList.Color := StrToColor('#002453');
  WizardForm.ComponentsList.Font.Color := clWhite;
  WizardForm.ReadyMemo.StyleElements := [seBorder];
  WizardForm.ReadyMemo.Color := StrToColor('#002453');
  WizardForm.ReadyMemo.Font.Color := clWhite;
  OtherPage.Edits[0].StyleElements := [seBorder];
  OtherPage.Edits[0].Color := StrToColor('#002453');
  OtherPage.Edits[0].Font.Color := clWhite;
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := (PageID = OtherPage.ID) and not WizardIsComponentSelected('flother');
end;

function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if (CurPageID = OtherPage.ID) and not DirExists(RemoveBackslashUnlessRoot(OtherPage.Values[0]) + Generators) then
  begin
    SuppressibleMsgBox('There is no FL Studio in that folder. The right one has a folder Plugins\Fruity\Generators in it.', mbError, MB_OK, IDOK);
    Result := False;
  end;
  if CurPageID = wpReady then Result := AllFree(FilesInstalled, 'replaced');
end;
