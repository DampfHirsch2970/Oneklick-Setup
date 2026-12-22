@echo off
setlocal
cd /d "%SystemRoot%\System32"
set "ONEKLICKFILE=%~dp0Admin.ps1"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -Command "& ([scriptblock]::Create([IO.File]::ReadAllText($env:ONEKLICKFILE)))"
pause
