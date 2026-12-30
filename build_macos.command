#!/bin/bash
# Builds dist/DrittoLi.app. Needs Python 3.12 or newer from python.org.
set -e
cd "$(dirname "$0")"
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt pyinstaller==6.22.3
python -m PyInstaller --noconfirm --clean drittoli.spec
echo
echo "Done: dist/DrittoLi.app"
