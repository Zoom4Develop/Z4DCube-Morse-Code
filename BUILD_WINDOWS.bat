@echo off
setlocal
cd /d "%~dp0"
set "PLATFORMIO_NO_ANSI=true"
title Z4DCube MorseCode - Builder
set "SEL=%~1"
if not "%SEL%"=="" goto chosen
echo ==================================================
echo   Z4DCube MorseCode - one click build
echo ==================================================
echo   [1] ESP32 2.4 inch touch board
echo   [2] M5Stack Tab5
echo   [3] M5Stack Cardputer Adv
echo   [4] M5Stack StickS3
echo   [5] All boards
echo.
choice /c 12345 /n /m "Press 1 to 5: "
set "SEL=%errorlevel%"

:chosen
set "ENVS="
if "%SEL%"=="1" set "ENVS=cyd24"
if "%SEL%"=="2" set "ENVS=tab5"
if "%SEL%"=="3" set "ENVS=cardputer"
if "%SEL%"=="4" set "ENVS=sticks3"
if "%SEL%"=="5" set "ENVS=cyd24 cardputer sticks3 tab5"
if not defined ENVS goto badchoice
set "UP="
if /i "%~2"=="upload" set "UP=-t upload"

set "PY="
python --version >nul 2>&1
if not errorlevel 1 set "PY=python"
if defined PY goto havepy
py -3 --version >nul 2>&1
if not errorlevel 1 set "PY=py -3"
if not defined PY goto nopy

:havepy
echo.
echo Installing PlatformIO and esptool (needs internet the first time)...
%PY% -m pip install --upgrade platformio esptool pillow numpy
if errorlevel 1 goto fail

for %%E in (%ENVS%) do (
  echo.
  echo ===== Building %%E =====
  %PY% -m platformio run -e %%E %UP%
  if errorlevel 1 goto fail
)
echo.
echo DONE. Files are in build\Z4DCubeMorse_^<device^>
echo   *_factory.bin  flash at 0x0
echo   *_app.bin      flash at 0x10000
pause
exit /b 0

:nopy
echo [ERROR] Python is not installed. Install it from https://www.python.org/downloads/
echo and tick "Add python.exe to PATH".
pause
exit /b 1

:badchoice
echo Invalid choice. Use 1 to 5.
pause
exit /b 1

:fail
echo.
echo [ERROR] Build failed. Copy the red error lines above.
pause
exit /b 1
