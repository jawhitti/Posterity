' Builds LongblogAgents.msi with Windows Installer's own database API (msi.dll, through Windows Script Host):
'     cscript makemsi.vbs <folder> <output.msi>
' <folder> holds the files to install and agents.cab, a cabinet of the same files made by makecab (see MAKEMSI.BAT).
' The package installs the two Longblog agents and their manifests in Program Files\Longblog, registers the longblog:
' link type that the blog's pages use to start them, and adds a Start menu shortcut to the reader. It installs only on
' Windows Longhorn build 4051 with Palladium set up (ngconfig /config has put ngshadow.exe in %windir%\ngscb).
Option Explicit

Const msiOpenDatabaseModeCreate = 3
Const ProductCode = "{C63DC7AC-C8D1-4763-BEAF-7349D14A67FA}"
Const UpgradeCode = "{0360A549-8BF0-4DDF-B68D-9AE8D9C0E200}"

Dim installer, db, folder, fso, files, i, sequence
Set installer = CreateObject("WindowsInstaller.Installer")
Set fso = CreateObject("Scripting.FileSystemObject")
folder = WScript.Arguments(0)
Set db = installer.OpenDatabase(WScript.Arguments(1), msiOpenDatabaseModeCreate)

Sub Run(sql)
    Dim view
    Set view = db.OpenView(sql)
    view.Execute
    view.Close
End Sub

' Inserts one row; values are given as a string array, Null for an empty column.
Sub Insert(table, columns, values)
    Dim view, rec, n
    Set view = db.OpenView("SELECT " & columns & " FROM `" & table & "`")
    Set rec = installer.CreateRecord(UBound(values) + 1)
    For n = 0 To UBound(values)
        If Not IsNull(values(n)) Then
            If VarType(values(n)) = vbString Then rec.StringData(n + 1) = values(n) Else rec.IntegerData(n + 1) = values(n)
        End If
    Next
    view.Execute
    view.Modify 1, rec   ' msiViewModifyInsert
    view.Close
End Sub

' The tables this package uses, as the Windows Installer SDK defines them.
Run "CREATE TABLE `Property` (`Property` CHAR(72) NOT NULL, `Value` LONGCHAR NOT NULL LOCALIZABLE PRIMARY KEY `Property`)"
Run "CREATE TABLE `Directory` (`Directory` CHAR(72) NOT NULL, `Directory_Parent` CHAR(72), `DefaultDir` CHAR(255) NOT NULL LOCALIZABLE PRIMARY KEY `Directory`)"
Run "CREATE TABLE `Component` (`Component` CHAR(72) NOT NULL, `ComponentId` CHAR(38), `Directory_` CHAR(72) NOT NULL, `Attributes` SHORT NOT NULL, `Condition` CHAR(255), `KeyPath` CHAR(72) PRIMARY KEY `Component`)"
Run "CREATE TABLE `Feature` (`Feature` CHAR(38) NOT NULL, `Feature_Parent` CHAR(38), `Title` CHAR(64) LOCALIZABLE, `Description` CHAR(255) LOCALIZABLE, `Display` SHORT, `Level` SHORT NOT NULL, `Directory_` CHAR(72), `Attributes` SHORT NOT NULL PRIMARY KEY `Feature`)"
Run "CREATE TABLE `FeatureComponents` (`Feature_` CHAR(38) NOT NULL, `Component_` CHAR(72) NOT NULL PRIMARY KEY `Feature_`, `Component_`)"
Run "CREATE TABLE `File` (`File` CHAR(72) NOT NULL, `Component_` CHAR(72) NOT NULL, `FileName` CHAR(255) NOT NULL LOCALIZABLE, `FileSize` LONG NOT NULL, `Version` CHAR(72), `Language` CHAR(20), `Attributes` SHORT, `Sequence` SHORT NOT NULL PRIMARY KEY `File`)"
Run "CREATE TABLE `Media` (`DiskId` SHORT NOT NULL, `LastSequence` SHORT NOT NULL, `DiskPrompt` CHAR(64) LOCALIZABLE, `Cabinet` CHAR(255), `VolumeLabel` CHAR(32), `Source` CHAR(72) PRIMARY KEY `DiskId`)"
Run "CREATE TABLE `Registry` (`Registry` CHAR(72) NOT NULL, `Root` SHORT NOT NULL, `Key` CHAR(255) NOT NULL LOCALIZABLE, `Name` CHAR(255) LOCALIZABLE, `Value` LONGCHAR LOCALIZABLE, `Component_` CHAR(72) NOT NULL PRIMARY KEY `Registry`)"
Run "CREATE TABLE `Shortcut` (`Shortcut` CHAR(72) NOT NULL, `Directory_` CHAR(72) NOT NULL, `Name` CHAR(128) NOT NULL LOCALIZABLE, `Component_` CHAR(72) NOT NULL, `Target` CHAR(72) NOT NULL, `Arguments` CHAR(255), `Description` CHAR(255) LOCALIZABLE, `Hotkey` SHORT, `Icon_` CHAR(72), `IconIndex` SHORT, `ShowCmd` SHORT, `WkDir` CHAR(72) PRIMARY KEY `Shortcut`)"
Run "CREATE TABLE `RemoveFile` (`FileKey` CHAR(72) NOT NULL, `Component_` CHAR(72) NOT NULL, `FileName` CHAR(255) LOCALIZABLE, `DirProperty` CHAR(72) NOT NULL, `InstallMode` SHORT NOT NULL PRIMARY KEY `FileKey`)"
Run "CREATE TABLE `LaunchCondition` (`Condition` CHAR(255) NOT NULL, `Description` CHAR(255) NOT NULL LOCALIZABLE PRIMARY KEY `Condition`)"
Run "CREATE TABLE `AppSearch` (`Property` CHAR(72) NOT NULL, `Signature_` CHAR(72) NOT NULL PRIMARY KEY `Property`, `Signature_`)"
Run "CREATE TABLE `Signature` (`Signature` CHAR(72) NOT NULL, `FileName` CHAR(255) NOT NULL, `MinVersion` CHAR(20), `MaxVersion` CHAR(20), `MinSize` LONG, `MaxSize` LONG, `MinDate` LONG, `MaxDate` LONG, `Languages` CHAR(255) PRIMARY KEY `Signature`)"
Run "CREATE TABLE `DrLocator` (`Signature_` CHAR(72) NOT NULL, `Parent` CHAR(72), `Path` CHAR(255), `Depth` SHORT PRIMARY KEY `Signature_`, `Parent`, `Path`)"
Run "CREATE TABLE `InstallExecuteSequence` (`Action` CHAR(72) NOT NULL, `Condition` CHAR(255), `Sequence` SHORT PRIMARY KEY `Action`)"
Run "CREATE TABLE `InstallUISequence` (`Action` CHAR(72) NOT NULL, `Condition` CHAR(255), `Sequence` SHORT PRIMARY KEY `Action`)"

Insert "Property", "`Property`, `Value`", Array("ProductCode", ProductCode)
Insert "Property", "`Property`, `Value`", Array("UpgradeCode", UpgradeCode)
Insert "Property", "`Property`, `Value`", Array("ProductName", "Longblog Agents")
Insert "Property", "`Property`, `Value`", Array("ProductVersion", "1.3.0")
Insert "Property", "`Property`, `Value`", Array("ProductLanguage", "1033")
Insert "Property", "`Property`, `Value`", Array("Manufacturer", "Longblog")
Insert "Property", "`Property`, `Value`", Array("ALLUSERS", "1")

Insert "Directory", "`Directory`, `Directory_Parent`, `DefaultDir`", Array("TARGETDIR", Null, "SourceDir")
Insert "Directory", "`Directory`, `Directory_Parent`, `DefaultDir`", Array("ProgramFilesFolder", "TARGETDIR", ".")
Insert "Directory", "`Directory`, `Directory_Parent`, `DefaultDir`", Array("INSTALLDIR", "ProgramFilesFolder", "LONGBLOG|Longblog")
Insert "Directory", "`Directory`, `Directory_Parent`, `DefaultDir`", Array("ProgramMenuFolder", "TARGETDIR", ".")

' One component for the files, one for the link type and the shortcut.
Insert "Component", "`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`", Array("Agents", "{A98FC9D5-7351-4E5E-B12C-168D12433152}", "INSTALLDIR", 0, "lbreader.exe")
Insert "Component", "`Component`, `ComponentId`, `Directory_`, `Attributes`, `KeyPath`", Array("LinkType", "{807FEABD-C933-4B35-B667-8D168F53F099}", "INSTALLDIR", 4, "LinkCommand")
Insert "Feature", "`Feature`, `Title`, `Description`, `Display`, `Level`, `Directory_`, `Attributes`", Array("Longblog", "Longblog Agents", "The Longblog comment and reader agents", 1, 1, "INSTALLDIR", 0)
Insert "FeatureComponents", "`Feature_`, `Component_`", Array("Longblog", "Agents")
Insert "FeatureComponents", "`Feature_`, `Component_`", Array("Longblog", "LinkType")

' The files, in the order they are in the cabinet. ngshadow.exe is copied in beside them when an agent starts.
files = Array( _
    Array("lbcomment.exe", "LBCOMM~1.EXE|lbcomment.exe"), _
    Array("lbreader.exe", "LBREAD~1.EXE|lbreader.exe"), _
    Array("lbcomment_manifest.xml", "LBCOMM~1.XML|lbcomment_manifest.xml"), _
    Array("lbreader_manifest.xml", "LBREAD~1.XML|lbreader_manifest.xml"), _
    Array("AGENT.BAT", "AGENT.BAT"), _
    Array("LINK.BAT", "LINK.BAT"))
For i = 0 To UBound(files)
    Insert "File", "`File`, `Component_`, `FileName`, `FileSize`, `Attributes`, `Sequence`", _
        Array(files(i)(0), "Agents", files(i)(1), CLng(fso.GetFile(fso.BuildPath(folder, files(i)(0))).Size), 512, i + 1)
Next
Insert "Media", "`DiskId`, `LastSequence`, `Cabinet`", Array(1, UBound(files) + 1, "#agents.cab")
Insert "RemoveFile", "`FileKey`, `Component_`, `FileName`, `DirProperty`, `InstallMode`", Array("ngshadow", "Agents", "ngshadow.exe", "INSTALLDIR", 2)

' HKEY_CLASSES_ROOT\longblog: a link like longblog:read runs LINK.BAT with the link as its argument.
Insert "Registry", "`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`", Array("LinkName", 0, "longblog", Null, "URL:Longblog agent", "LinkType")
Insert "Registry", "`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`", Array("LinkProtocol", 0, "longblog", "URL Protocol", "", "LinkType")
Insert "Registry", "`Registry`, `Root`, `Key`, `Name`, `Value`, `Component_`", Array("LinkCommand", 0, "longblog\shell\open\command", Null, "cmd /c ""[INSTALLDIR]LINK.BAT"" %1", "LinkType")
Insert "Shortcut", "`Shortcut`, `Directory_`, `Name`, `Component_`, `Target`, `Arguments`, `Description`, `WkDir`", _
    Array("Reader", "ProgramMenuFolder", "LONGBL~1|Longblog Reader", "LinkType", "[INSTALLDIR]LINK.BAT", "longblog:read", "Read Longblog's subscriber-only entries", "INSTALLDIR")

' Longhorn build 4051 only, and only with Palladium set up: AppSearch looks for ngshadow.exe and sets NGSHADOW if it's there.
' Windows Installer checks launch conditions in no set order, so the Palladium check passes on other builds and leaves
' the refusal there to the build check.
Insert "Signature", "`Signature`, `FileName`", Array("ngshadow", "ngshadow.exe")
Insert "DrLocator", "`Signature_`, `Path`, `Depth`", Array("ngshadow", "[WindowsFolder]ngscb", 0)
Insert "AppSearch", "`Property`, `Signature_`", Array("NGSHADOW", "ngshadow")
Insert "LaunchCondition", "`Condition`, `Description`", Array("WindowsBuild = 4051", "Longblog runs only on Windows Longhorn build 4051, the preview handed out at PDC 2003. It can't be installed on this version of Windows.")
Insert "LaunchCondition", "`Condition`, `Description`", Array("WindowsBuild <> 4051 OR NGSHADOW", "Palladium isn't set up on this computer. Run ngconfig /config, restart, and then run this installer again.")

' The standard actions, in the SDK's suggested order.
sequence = Array( _
    "AppSearch", 50, "LaunchConditions", 100, "CostInitialize", 800, "FileCost", 900, "CostFinalize", 1000, "InstallValidate", 1400, "InstallInitialize", 1500, _
    "ProcessComponents", 1600, "RemoveRegistryValues", 2600, "RemoveShortcuts", 3200, "RemoveFiles", 3500, _
    "InstallFiles", 4000, "CreateShortcuts", 4500, "WriteRegistryValues", 5000, "RegisterProduct", 6100, _
    "PublishFeatures", 6300, "PublishProduct", 6400, "InstallFinalize", 6600)
For i = 0 To UBound(sequence) Step 2
    Insert "InstallExecuteSequence", "`Action`, `Sequence`", Array(sequence(i), sequence(i + 1))
Next
sequence = Array("AppSearch", 50, "LaunchConditions", 100, "CostInitialize", 800, "FileCost", 900, "CostFinalize", 1000, "ExecuteAction", 1300)
For i = 0 To UBound(sequence) Step 2
    Insert "InstallUISequence", "`Action`, `Sequence`", Array(sequence(i), sequence(i + 1))
Next

' The cabinet goes inside the package, as the stream the Media table names.
Dim view, rec
Set view = db.OpenView("SELECT `Name`, `Data` FROM `_Streams`")
Set rec = installer.CreateRecord(2)
rec.StringData(1) = "agents.cab"
rec.SetStream 2, fso.BuildPath(folder, "agents.cab")
view.Execute
view.Modify 1, rec
view.Close

' Summary information: an Intel package in English, Windows Installer 2.0, compressed, with a new package code.
Dim info
Set info = db.SummaryInformation(20)
info.Property(2) = "Installation Database"
info.Property(3) = "Longblog Agents"
info.Property(4) = "Longblog"
info.Property(7) = "Intel;1033"
info.Property(9) = Left(CreateObject("Scriptlet.TypeLib").Guid, 38)
info.Property(14) = 200
info.Property(15) = 2
info.Persist
db.Commit
WScript.Echo "Wrote " & WScript.Arguments(1)
