import os
import subprocess
import sys

QUI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def test_versione():
    from drittoli import __version__
    assert subprocess.check_output([sys.executable, 'main.py', '--version'], cwd=QUI, text=True).strip() == __version__
    assert '## ' + __version__ in open(os.path.join(QUI, 'CHANGELOG.md'), encoding='utf-8').read()


def test_completo(tmp_path):
    e = dict(os.environ, PYTHONPATH=QUI)
    r = subprocess.run([sys.executable, os.path.join(QUI, 'main.py'), '--self-test'], cwd=tmp_path, env=e, capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr


def test_testi_in_nove_lingue():
    import json
    for k, v in json.load(open(os.path.join(QUI, 'drittoli', 'assets', 'lingue.json'), encoding='utf-8')).items():
        assert len(v) == 9 and all(v), k
