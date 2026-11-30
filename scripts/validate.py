#!/usr/bin/env python3
"""Offline checks (NOT a runtime or hardware test)."""
from pathlib import Path
import json,re,sys
root=Path(__file__).resolve().parents[1]
errors=[]
for level in (1,2):
    base=root/f'Wokwi/Level-{level}'
    sketch=(base/'sketch.ino').read_text(encoding='utf-8')
    diagram=json.loads((base/'diagram.json').read_text(encoding='utf-8'))
    flow=json.loads((root/f'Node-RED/level-{level}-flow.json').read_text(encoding='utf-8'))
    ids=[n['id'] for n in flow]
    if len(ids)!=len(set(ids)):errors.append(f'level {level}: duplicate node ID')
    targets=set(ids)
    for n in flow:
        for links in n.get('wires',[]):
            for target in links:
                if target not in targets: errors.append(f'level {level}: missing wire target {target}')
    nims=set(re.findall(r'iot/([0-9]+)/',sketch))
    flow_topics=' '.join(str(n.get('topic','')) for n in flow if 'topic' in n)
    nims |=set(re.findall(r'iot/([0-9]+)/',flow_topics))
    if len(nims)!=1:errors.append(f'level {level}: inconsistent NIM in topics: {nims}')
    if sketch.count('broker.emqx.io')==0 or any(n.get('type')=='mqtt-broker' and n.get('broker')!='broker.emqx.io' for n in flow): errors.append(f'level {level}: wrong broker')
    for topic in ['sensor/suhu','aktuator/led','status/led']:
        if not any(('iot/'+next(iter(nims), 'MISSING')+'/'+topic)==n.get('topic') for n in flow):errors.append(f'level {level}: topic {topic} missing in Node-RED')
    if not any(n.get('type')=='ui_gauge' and n.get('min')==0 and n.get('max')==50 for n in flow):errors.append(f'level {level}: gauge 0..50 missing')
    switches=[n for n in flow if n.get('type')=='ui_switch']
    if not any(n.get('onvalue')=='ON' and n.get('offvalue')=='OFF' and n.get('passthru')==False for n in switches):errors.append(f'level {level}: LED switch invalid')
    if level==2:
        if not any(n.get('type')=='ui_slider' and n.get('min')==0 and n.get('max')==255 for n in flow):errors.append('level 2: slider invalid')
        if not any(n.get('topic','').endswith('alarm/suhu') for n in flow):errors.append('level 2: alarm topic missing')
        if '> 35' not in sketch: errors.append('level 2: threshold >35 missing')
    if not any(p['type']=='wokwi-dht22' for p in diagram.get('parts',[])):errors.append(f'level {level}: DHT22 not in diagram')
    if not (base/'libraries.txt').is_file():errors.append(f'level {level}: libraries.txt missing')
    print(f'[CHECK] Level {level}: {len(flow)} Node-RED nodes, {len(diagram["parts"])} Wokwi parts, NIM {",".join(nims) if nims else "MISSING"}')
if errors:
    print('\n'.join('[FAIL] '+e for e in errors));sys.exit(1)
print('[OK] Static package checks passed. Live Wokwi/EMQX testing still required.')
