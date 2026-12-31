@echo off
setlocal
cd /d "%~dp0"
if not defined UE_ROOT set "UE_ROOT=C:\Users\elad_\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Build\Build.version" if exist "C:\Program Files\Epic Games\UE_5.9\Engine\Build\Build.version" set "UE_ROOT=C:\Program Files\Epic Games\UE_5.9"
set "UE_PYTHON=%UE_ROOT%\Engine\Binaries\ThirdParty\Python3\Win64\python.exe"
if exist "%UE_PYTHON%" (
  "%UE_PYTHON%" Tools\build.py %*
) else if exist "%LocalAppData%\Programs\Python\Python312\python.exe" (
  "%LocalAppData%\Programs\Python\Python312\python.exe" Tools\build.py %*
) else (
  where py >nul 2>&1 && (py -3 Tools\build.py %*) || (python Tools\build.py %*)
)
exit /b %errorlevel%
