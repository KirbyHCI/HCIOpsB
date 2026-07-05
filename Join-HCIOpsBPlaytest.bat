@echo off
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File ".\scripts\Join-HCIOpsBPlaytest.ps1" %*
pause
