"""Локальная выгрузка журнала без имён, телефонов и паролей."""
import csv
import json
import sqlite3
from pathlib import Path
from xml.etree import ElementTree as ET

root = Path(__file__).resolve().parent
out = root / 'out'
out.mkdir(exist_ok=True)
db = sqlite3.connect((root / 'club.db').as_uri() + '?mode=ro', uri=True)
db.row_factory = sqlite3.Row
cursor = db.execute("""
    SELECT v.id, v.stamp, p.client_id, p.id AS pass_id, t.title AS plan, v.staff_id
    FROM visits v JOIN passes p ON p.id=v.pass_id JOIN plans t ON t.id=p.plan_id
    ORDER BY v.id
""")
fields = [col[0] for col in cursor.description]
rows = [dict(row) for row in cursor]
db.close()
(out / 'visits.json').write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding='utf8')
with (out / 'visits.csv').open('w', encoding='utf-8-sig', newline='') as file:
    writer = csv.DictWriter(file, fieldnames=fields)
    writer.writeheader()
    writer.writerows(rows)
tree = ET.Element('visits')
for row in rows:
    entry = ET.SubElement(tree, 'visit')
    for key, value in row.items():
        ET.SubElement(entry, key).text = str(value)
ET.indent(tree)
ET.ElementTree(tree).write(out / 'visits.xml', encoding='utf-8', xml_declaration=True)
# В YAML каждая запись представлена словарём в поточном стиле.
lines = ['- ' + json.dumps(row, ensure_ascii=False) for row in rows]
(out / 'visits.yaml').write_text('\n'.join(lines or ['[]'])+'\n', encoding='utf8')
print('Выгружено посещений:', len(rows))
