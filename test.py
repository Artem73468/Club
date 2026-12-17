"""Интеграционная проверка на отдельной временной базе."""
import sqlite3
import tempfile
import shutil
import subprocess
import sys
import json
import csv
import xml.etree.ElementTree as ET
from pathlib import Path

exe = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)
    shutil.copytree('sql', path/'sql')
    shutil.copy('export.py', path)
    def run(data):
        result = subprocess.run([exe], cwd=tmp, input=data, capture_output=True,
                                encoding='utf8', check=True, timeout=15)
        return result.stdout

    log = run("""2
Мария
79000000003
maria
pass123
1
admin
admin123
4
3
Мария Белова
79000000003
1
Белова
5
3
1
6
3
6
3
6
2
5
3
3
6
4
6
4
7
0
0
""")
    assert log.count('Вход зарегистрирован') == 3 and 'Мария Белова' in log, log
    assert log.count('Нет действующего') == 2
    assert 'Нет доступа' in run('1\nboss\nboss123\n6\n7\n0\n0\n')
    assert 'Проверьте' in run('1\nadmin\nwrong\n0\n')
    client = run('1\nmaria\npass123\n0\n')
    assert 'Исчерпан' in client and 'Старт' not in client
    run('2\nДубль\n79000000004\nmaria\npass123\n0\n')
    db = sqlite3.connect(path/'club.db')
    assert db.execute('SELECT count(*) FROM clients').fetchone()==(3,)
    assert db.execute('SELECT remaining FROM balance ORDER BY id').fetchall()==[(7,),(1,),(0,),(None,)]
    assert not db.execute('PRAGMA foreign_key_check').fetchall()
    db.close()
    subprocess.run([sys.executable,'export.py'],cwd=tmp,check=True)
    out = path/'out'
    rows = json.loads((out/'visits.json').read_text(encoding='utf8'))
    assert len(rows)==len(ET.parse(out/'visits.xml').getroot())==4
    with (out/'visits.csv').open(encoding='utf-8-sig') as f:
        assert len(list(csv.DictReader(f)))==4
    assert rows == [json.loads(s[2:]) for s in (out/'visits.yaml').read_text(encoding='utf8').splitlines()]
    print('OK')
