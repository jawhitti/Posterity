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
%FW%\csc.exe /nologo /out:%WEB%\bin\lbweb.exe /r:System.Web.dll %~dp0web\lbweb.cs
set PATH=%FW%;%PATH%
start "Longblog" %WEB%\bin\lbweb.exe %WEB%
ping -n 6 127.0.0.1 >nul
start http://localhost:8080/
