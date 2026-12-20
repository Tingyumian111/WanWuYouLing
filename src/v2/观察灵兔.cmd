@echo off
setlocal
set "GODOT=D:\tool\GODOT\Godot_v4.8-stable_win64.exe"
if defined GODOT_4 set "GODOT=%GODOT_4%"
if exist "%GODOT%" (
  start "" "%GODOT%" --path "%~dp0."
  exit /b 0
)
if exist "%~dp0dist\WanWuYouLing-Neural\WanWuYouLing-Neural.exe" (
  start "" "%~dp0dist\WanWuYouLing-Neural\WanWuYouLing-Neural.exe"
  exit /b 0
)
echo Please open project.godot with the Godot 4.8 Standard editor.
pause
