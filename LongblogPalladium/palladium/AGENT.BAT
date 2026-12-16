@echo off
rem Starts one of Longblog's nexus agents in the nexus:
rem     AGENT.BAT lbcomment     post a comment from a trusted window
rem     AGENT.BAT lbreader      read the subscriber-only entries in a trusted window
rem     AGENT.BAT lbstream      watch the newest subscriber-only entry arrive word by word in a trusted window
rem Run RUN.BAT first. Palladium must be configured (ngconfig /config) and the display at 1024x768, 32-bit colour.
rem NGSDK is the NGSCB SDK folder, for ngmangen.exe; it is needed the first time each agent runs.
cd /d C:\LONGBLOG\agents
copy /y %windir%\ngscb\ngshadow.exe . >nul
if not exist %1_manifest.xml %NGSDK%\bin\ngmangen.exe -p %1_manifest.xml -v _System.Debuggable TRUE
ngconfig /start
ngshadow %1.exe
