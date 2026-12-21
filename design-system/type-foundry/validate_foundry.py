#!/usr/bin/env python3
import argparse,json,sys
from pathlib import Path
from fontTools.ttLib import TTFont
ROOT=Path(__file__).resolve().parent
p=argparse.ArgumentParser(); p.add_argument('--full',action='store_true'); a=p.parse_args()
data=json.loads((ROOT/'font-catalog.json').read_text(encoding='utf-8')); fonts=data.get('fonts',[])
if len(fonts)!=133 or len({f['family'] for f in fonts})!=133: sys.exit('FAIL: expected 133 unique font cuts')
items=fonts if a.full else [fonts[i] for i in [0,1,7,18,32,47,66,84,103,116,132]]
for s in items:
 path=ROOT/'generated'/s['file']
 if not path.exists() or path.read_bytes()[:4]!=b'wOF2': sys.exit(f'FAIL: invalid/missing {path.name}')
 f=TTFont(path,lazy=True); cmap=set().union(*(set(t.cmap) for t in f['cmap'].tables))
 if f['name'].getDebugName(1)!=s['family'] or not all(ord(c) in cmap for c in 'AaZz0123456789АЯаёїґЄІЇΩαβγ'): sys.exit(f'FAIL: {s["id"]}')
 f.close()
print(f'PASS: 133 catalog entries; {len(items)} WOFF2 files validated; Latin/Cyrillic/Greek coverage.')
