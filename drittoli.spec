# Ricetta PyInstaller: un .exe su Windows, un'app su macOS, un eseguibile su Linux.
import re
import sys
from pathlib import Path

from PyInstaller.utils.hooks import collect_all, collect_delvewheel_libs_directory

version = re.search(r'__version__ = "(.+?)"', Path("drittoli/__init__.py").read_text("utf-8")).group(1)
datas, binaries, hidden = collect_all("osmium")
if sys.platform == "win32":
    datas, binaries = collect_delvewheel_libs_directory("osmium", datas=datas, binaries=binaries)

a = Analysis(
    ["main.py"],
    binaries=binaries,
    datas=datas + [("drittoli/assets", "drittoli/assets"), ("LICENSE", "."), ("THIRD_PARTY.md", ".")],
    hiddenimports=hidden + ["drittoli.app", "drittoli.legami", "drittoli.mappe", "drittoli.selftest"],
    excludes=["tkinter", "pytest", "matplotlib", "geopandas"],
)
pyz = PYZ(a.pure)

if sys.platform == "darwin":
    exe = EXE(pyz, a.scripts, exclude_binaries=True, name="DrittoLi", console=False)
    folder = COLLECT(exe, a.binaries, a.datas, name="DrittoLi")
    app = BUNDLE(
        folder, name="DrittoLi.app", icon="drittoli/assets/icon.icns",
        bundle_identifier="lab.crossroad.drittoli", version=version,
        info_plist={
            "NSHighResolutionCapable": True,
            "NSRemovableVolumesUsageDescription": "DrittoLi copia mappe e aggiornamenti sul navigatore collegato.",
            "NSAppTransportSecurity": {"NSAllowsLocalNetworking": True},
        },
    )
else:
    exe = EXE(pyz, a.scripts, a.binaries, a.datas, name="DrittoLi", console=False,
              icon="drittoli/assets/icon.ico", upx=False)
