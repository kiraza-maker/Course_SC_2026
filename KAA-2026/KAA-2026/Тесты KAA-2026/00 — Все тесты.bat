@echo off
setlocal
chcp 65001 >nul
node "%~dp0check.cjs" %*
set "result=%errorlevel%"
echo(
pause
exit /b %result%
