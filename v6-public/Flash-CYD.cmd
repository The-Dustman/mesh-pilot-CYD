@echo off
setlocal
cd /d "%~dp0"
set "CYDPY=%USERPROFILE%\.platformio\penv\Scripts\python.exe"
if not exist "%CYDPY%" (
  echo PlatformIO Python was not found. This package uses the PlatformIO installation on your PC.
  pause
  exit /b 1
)
"%CYDPY%" "%~dp0flash_cyd.py" %*
if errorlevel 1 (
  echo Flash did not complete. Keep the output above for troubleshooting.
  pause
  exit /b 1
)
pause
exit /b 0
