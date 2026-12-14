@echo off
rem Started by Windows when a longblog: link is clicked in the blog's pages:
rem     longblog:comment    the comment agent
rem     longblog:read       the reader agent
echo %1 | findstr /i "read" >nul && goto read
call "%~dp0AGENT.BAT" lbcomment
goto :eof
:read
call "%~dp0AGENT.BAT" lbreader
