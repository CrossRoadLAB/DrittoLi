@echo off
setlocal
title DrittoLi - Aggiorna mappe
cd /d "%~dp0"
set "DATI=%LOCALAPPDATA%\CrossRoadNAV"
set "PY=%DATI%\python\Scripts\python.exe"
if exist "%PY%" goto controlla
set "BASE="
where py >nul 2>nul && set "BASE=py -3"
if not defined BASE where python >nul 2>nul && set "BASE=python"
if not defined BASE (
  echo Serve Python: scaricalo da https://www.python.org/downloads/ e spunta "Add to PATH".
  pause
  exit /b 1
)
%BASE% -c "import sys;sys.exit(not((3,9)<=sys.version_info[:2]<=(3,15) and sys.maxsize>2**32))"
if errorlevel 1 (
  echo Serve Python a 64 bit, dalla versione 3.9 in poi.
  pause
  exit /b 1
)
echo Primo avvio: preparo il programma, ci vuole qualche minuto...
%BASE% -m venv "%DATI%\python" || goto errore
:controlla
"%PY%" -c "import osmium,shapely,numpy,PIL" >nul 2>nul && goto avvia
"%PY%" -m pip install --only-binary :all: osmium shapely numpy pillow || goto errore
:avvia
start "" "%DATI%\python\Scripts\pythonw.exe" "%~dp0aggiorna.py"
exit /b 0
:errore
echo.
echo Qualcosa non ha funzionato: manda una foto di questa finestra.
pause
exit /b 1
