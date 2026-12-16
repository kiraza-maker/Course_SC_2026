@echo off
setlocal
chcp 65001 >nul
node "%~dp0check.cjs" --stage=4 %*
set "result=%errorlevel%"
echo(
pause
exit /b %result%
