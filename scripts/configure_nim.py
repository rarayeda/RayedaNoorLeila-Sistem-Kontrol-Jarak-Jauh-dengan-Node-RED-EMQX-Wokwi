#!/usr/bin/env python3
"""Consistently configure both Wokwi sketches and both Node-RED flows."""
import sys, json, re
from pathlib import Path
root = Path(__file__).resolve().parents[1]
if len(sys.argv) != 2 or not re.fullmatch(r'[0-9]{6,20}',sys.argv[1]):
    raise SystemExit('Usage: python3 scripts/configure_nim.py 2410010272')
new=sys.argv[1]
files = [root/f'Wokwi/Level-{l}/sketch.ino' for l in (1,2)] + [root/f'Node-RED/level-{l}-flow.json' for l in (1,2)]
for file in files:
    content=file.read_text(encoding='utf-8')
    # Replace prior numeric prefixes and the NIM printed in source and title.
    old_prefixes=set(re.findall(r'iot/([A-Za-z0-9_-]+)/',content))
    for old in old_prefixes:
        content=content.replace('iot/'+old+'/', 'iot/'+new+'/')
        if old.isdigit():
            content=content.replace(old,new)
    file.write_text(content,encoding='utf-8')
    if file.suffix=='.json': json.loads(content)
(root/'.nim').write_text(new+'\n',encoding='utf-8')
print('[OK] NIM and MQTT topics configured:',new)
print('[NEXT] bash scripts/start.sh 1 (atau 2). Also copy updated Wokwi files into each Wokwi project.')
