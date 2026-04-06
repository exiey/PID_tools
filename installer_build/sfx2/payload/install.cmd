@echo off
setlocal
chcp 65001 >nul
set "TARGET=%LocalAppData%\PID_tools"
if not exist "%TARGET%" mkdir "%TARGET%"
robocopy "%~dp0app" "%TARGET%" /E /NFL /NDL /NJH /NJS /NP >nul
powershell -NoProfile -ExecutionPolicy Bypass -Command "$s=New-Object -ComObject WScript.Shell; $sc=$s.CreateShortcut([System.IO.Path]::Combine($env:USERPROFILE,'Desktop','PID????.lnk')); $sc.TargetPath=[System.IO.Path]::Combine($env:LocalAppData,'PID_tools','PID_tools.exe'); $sc.WorkingDirectory=[System.IO.Path]::Combine($env:LocalAppData,'PID_tools'); $sc.IconLocation=[System.IO.Path]::Combine($env:LocalAppData,'PID_tools','PID_tools.exe'); $sc.Save()"
start "" "%TARGET%\PID_tools.exe"
exit /b 0
