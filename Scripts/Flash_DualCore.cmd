@echo off
setlocal

rem Optional ST-LINK serial override. Leave empty to use the launch configuration.
set "STLINK_SN="

powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Flash.ps1" -Target DualCore %*
exit /b %errorlevel%
