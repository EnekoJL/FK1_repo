@echo off
rem FK1 Telemetry Viewer (Windows): double click to start it.
rem First run: creates a Python environment in .venv here and installs
rem requirements.txt (needs internet once). Then runs run.py, which opens
rem http://localhost:8050 in the browser. Close this window to stop it.
setlocal
title FK1 Telemetry Viewer
cd /d "%~dp0"
set "VPY=%~dp0.venv\Scripts\python.exe"

if not exist "%~dp0.venv\fk1_ready" (
  echo Primera vez: preparando Python para el visor ^(solo se hace una vez^)...
  if not exist "%VPY%" (
    py -3 -m venv "%~dp0.venv" 2>nul || python -m venv "%~dp0.venv" || goto :nopython
  )
  "%VPY%" -m pip install --disable-pip-version-check -q -r requirements.txt || goto :pipfail
  echo ok> "%~dp0.venv\fk1_ready"
)

"%VPY%" run.py %*
if errorlevel 1 pause
exit /b

:nopython
echo.
echo No encuentro Python 3 en Windows. Instala Python 3.10 o superior desde python.org
echo ^(marca "Add python.exe to PATH"^) y vuelve a abrir este .bat.
pause
exit /b 1

:pipfail
echo.
echo No se pudieron instalar los paquetes ^(hace falta internet la primera vez^).
pause
exit /b 1
