@echo off
rem Started by Windows when a longblog: link is clicked in the blog's pages:
rem     longblog:comment    the comment agent
rem     longblog:read       the reader agent
rem     longblog:stream     the streaming agent
echo %1 | findstr /i "read" >nul && goto read
echo %1 | findstr /i "stream" >nul && goto stream
call %~dp0AGENT.BAT lbcomment
goto :eof
:read
call %~dp0AGENT.BAT lbreader
goto :eof
:stream
call %~dp0AGENT.BAT lbstream
