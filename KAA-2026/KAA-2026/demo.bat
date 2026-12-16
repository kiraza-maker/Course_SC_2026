@echo off
setlocal
chcp 65001 >nul
pushd "%~dp0"
set "config=Debug"
if /I "%~1"=="Release" set "config=Release"
set "exe=%config%\KAA-2026.exe"
if not exist "%exe%" (
    echo Сначала соберите решение KAA-2026.sln для x86.
    goto fail
)
"%exe%" -in:control.kaa -js:%config%\program.js
if errorlevel 1 goto fail
echo Введите на отдельных строках 5, Alice и A
node "%config%\program.js"
if errorlevel 1 goto fail
popd
pause
exit /b 0
:fail
popd
pause
exit /b 1
