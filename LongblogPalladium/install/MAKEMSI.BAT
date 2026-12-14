@echo off
rem Builds LongblogAgents.msi from the agents in C:\LONGBLOG\agents, with Windows Installer's database API and
rem makecab, both part of Windows:
rem     MAKEMSI.BAT
rem The agents' manifests must exist: start each agent once with AGENT.BAT, which makes them with ngmangen.
set SRC=C:\LONGBLOG\agents
set STAGE=%TEMP%\lbmsi
set OUT=C:\LONGBLOG\web\LongblogAgents.msi
if exist %STAGE% rmdir /s /q %STAGE%
mkdir %STAGE%
for %%f in (lbcomment.exe lbreader.exe lbcomment_manifest.xml lbreader_manifest.xml) do copy /y %SRC%\%%f %STAGE% >nul
copy /y %~dp0AGENT.BAT %STAGE% >nul
copy /y %~dp0LINK.BAT %STAGE% >nul
rem The cabinet lists the files in the order of the File table's Sequence column.
(
echo .Set CabinetNameTemplate=agents.cab
echo .Set DiskDirectoryTemplate=%STAGE%
echo .Set Cabinet=on
echo .Set Compress=on
echo .Set MaxDiskSize=0
echo .Set InfFileName=%STAGE%\setup.inf
echo .Set RptFileName=%STAGE%\setup.rpt
echo %STAGE%\lbcomment.exe
echo %STAGE%\lbreader.exe
echo %STAGE%\lbcomment_manifest.xml
echo %STAGE%\lbreader_manifest.xml
echo %STAGE%\AGENT.BAT
echo %STAGE%\LINK.BAT
) > %STAGE%\agents.ddf
makecab /f %STAGE%\agents.ddf /l %STAGE% >nul
if exist %OUT% del %OUT%
cscript //nologo %~dp0makemsi.vbs %STAGE% %OUT%
