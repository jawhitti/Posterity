@echo off
rem Starts one of Longblog's agents in the nexus, from the folder the installer put them in:
rem     AGENT.BAT lbcomment     post a comment from a trusted window
rem     AGENT.BAT lbreader      read the subscriber-only entries in a trusted window
rem Palladium must be configured (ngconfig /config) and the display at 1024x768, 32-bit colour.
cd /d "%~dp0"
copy /y %windir%\ngscb\ngshadow.exe . >nul
ngconfig /start
ngshadow %1.exe
