@echo off
cd /d "%~dp0flasher"
start http://localhost:8000
python -m http.server 8000
if errorlevel 1 py -3 -m http.server 8000
pause
