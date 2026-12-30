"""DrittoLi: mappe, app, voci e cartelli per il navigatore. Senza argomenti apre la finestra."""
import os
import sys


def main():
    a = sys.argv[1:]
    from drittoli import __version__
    if a[:1] == ["--version"]:
        print(__version__)
        return 0
    if a[:1] == ["--self-test"]:
        from drittoli.selftest import run
        return run()
    if a[:1] == ["--converti"]:
        from drittoli import mappe
        return mappe.da_programma(a[1:])
    from drittoli.app import main as avvia
    return avvia(a)


if __name__ == "__main__":
    c = main()
    sys.stdout and sys.stdout.flush()
    if 'drittoli.app' in sys.modules and not c: sys.modules['drittoli.app'].esci()    # ferma anche la conversione in corso
    os._exit(c or 0)
