@echo off
rem Builds dist\DrittoLi.exe. Needs Python 3.12 or newer from python.org.
cd /d "%~dp0"
py -3 -m venv .venv || goto :error
call .venv\Scripts\activate.bat || goto :error
python -m pip install -r requirements.txt pyinstaller==6.22.3 || goto :error
python -m PyInstaller --noconfirm --clean drittoli.spec || goto :error
echo.
echo Done: dist\DrittoLi.exe
pause
exit /b 0
:error
echo.
echo Build failed. Read the messages above.
pause
exit /b 1
