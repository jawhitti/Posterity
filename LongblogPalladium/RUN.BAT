@echo off
set FW=%windir%\Microsoft.NET\Framework\v1.2.30703
set WFS=%windir%\system32\WinFS
set REFS=/r:%WFS%\API\System.Storage.dll /r:%WFS%\API\System.Storage.Schemas.dll /r:%windir%\Microsoft.NET\Avalon\WinCorLib.dll /r:System.Data.dll
set OUT=C:\LONGBLOG
set WEB=%OUT%\web
if not exist %WEB%\bin mkdir %WEB%\bin
copy /y %~dp0Longblog.xml %WFS%\schema
net stop WinFPM /y
net start WinFPM
copy /y %~dp0WinFS_API_Mapping.xml %OUT% >nul
%FW%\csc.exe /nologo /t:library /out:%WEB%\bin\Longblog.dll %REFS% /res:%OUT%\WinFS_API_Mapping.xml,WinFS_API_Mapping.xml %~dp0Longblog.cs
copy /y %~dp0web\*.aspx %WEB% >nul
copy /y %~dp0web\*.aspx.cs %WEB% >nul
copy /y %~dp0web\*.ashx %WEB% >nul
copy /y %~dp0web\web.config %WEB% >nul
%FW%\csc.exe /nologo /t:library /out:%WEB%\bin\Attestation.dll /r:System.Web.dll %~dp0web\Attestation.cs
rem The Palladium pieces, if palladium\build.sh has built them: VerifyQuote for the server, and the agents it trusts.
if exist %~dp0palladium\out\lbquote.dll copy /y %~dp0palladium\out\lbquote.dll %WEB%\bin >nul
if not exist %OUT%\agents mkdir %OUT%\agents
if exist %~dp0palladium\out\lbcomment.exe copy /y %~dp0palladium\out\*.exe %OUT%\agents >nul
copy /y %~dp0palladium\*.BAT %OUT%\agents >nul
rem longblog: links in the blog's pages start the agents through LINK.BAT.
reg add HKCR\longblog /ve /d "URL:Longblog agent" /f >nul
reg add HKCR\longblog /v "URL Protocol" /d "" /f >nul
reg add HKCR\longblog\shell\open\command /ve /d "cmd /c C:\LONGBLOG\agents\LINK.BAT %%1" /f >nul
%FW%\csc.exe /nologo /out:%WEB%\bin\lbweb.exe /r:System.Web.dll %~dp0web\lbweb.cs
set PATH=%FW%;%PATH%
start "Longblog" %WEB%\bin\lbweb.exe %WEB%
ping -n 6 127.0.0.1 >nul
start http://localhost:8080/
