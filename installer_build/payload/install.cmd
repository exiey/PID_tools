@echo off
setlocal
chcp 65001 >nul
set "APP_NAME=PID????"
set "TARGET=%LocalAppData%\PID_tools"
set "DESKTOP=%USERPROFILE%\Desktop"
set "STARTMENU=%AppData%\Microsoft\Windows\Start Menu\Programs"

if not exist "%TARGET%" mkdir "%TARGET%"
robocopy "%~dp0app" "%TARGET%" /E /NFL /NDL /NJH /NJS /NP >nul

powershell -NoProfile -ExecutionPolicy Bypass -Command "$s=New-Object -ComObject WScript.Shell; $sc=$s.CreateShortcut([System.IO.Path]::Combine($env:USERPROFILE,'Desktop','PID????.lnk')); $sc.TargetPath=[System.IO.Path]::Combine($env:LocalAppData,'PID_tools','PID_tools.exe'); $sc.WorkingDirectory=[System.IO.Path]::Combine($env:LocalAppData,'PID_tools'); $sc.IconLocation=[System.IO.Path]::Combine($env:LocalAppData,'PID_tools','PID_tools.exe'); $sc.Save(); $sm=$s.CreateShortcut([System.IO.Path]::Combine($env:AppData,'Microsoft','Windows','Start Menu','Programs','PID????.lnk')); $sm.TargetPath=[System.IO.Path]::Combine($env:LocalAppData,'PID_tools','PID_tools.exe'); $sm.WorkingDirectory=[System.IO.Path]::Combine($env:LocalAppData,'PID_tools'); $sm.IconLocation=[System.IO.Path]::Combine($env:LocalAppData,'PID_tools','PID_tools.exe'); $sm.Save()"

(
  echo @echo off
  echo setlocal
  echo taskkill /IM PID_tools.exe /F ^>nul 2^>^&1
  echo timeout /t 1 /nobreak ^>nul
  echo del "%USERPROFILE%\Desktop\PID????.lnk" ^>nul 2^>^&1
  echo del "%AppData%\Microsoft\Windows\Start Menu\Programs\PID????.lnk" ^>nul 2^>^&1
  echo rmdir /S /Q "%LocalAppData%\PID_tools"
) > "%TARGET%\uninstall.cmd"

start "" "%TARGET%\PID_tools.exe"
exit /b 0
