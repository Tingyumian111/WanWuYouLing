"""Build an offline trace inspector from 60 Hz native logs, 10 Hz snapshots."""
import csv, json, pathlib, base64, collections
root=pathlib.Path(__file__).resolve().parent
def read(stem):
    with open(root/(stem+'.csv'),encoding='utf-8-sig') as f:
        yield from csv.DictReader(f)
data={}
for row in read('traces'):
    key=row['seed']
    case=data.setdefault(key,{'runs':{},'turn':int(row['turn'])})
    runs=case['runs'].setdefault(row['variant'],{})
    logs=runs.setdefault(row['who'],[])
    logs.append([int(row['frame']),*[round(float(row[k]),2) for k in ['x','y','bx','by']],int(row['visible']),int(row['hit'])])
for row in read('holdout'):
    if row['seed'] not in data:continue
    case=data[row['seed']]
    mode=row['mode']
    if mode in case['runs']:
        assert case['runs'][mode]['0'][-1][-1]==int(row['hit'])
        case.setdefault('score',{})[mode]=[int(row[k])for k in ['hit','front','cut','stolen','escape']]
grids=collections.defaultdict(bytearray)
for row in read('relief'):
    grids[row['seed']].append(255 if int(row['water']) else min(254,max(0,round((int(row['z'])/10+10)*2))))
for key,case in data.items():
    assert len(grids[key])==161*145
    case['map']=base64.b64encode(grids[key]).decode()
folder=root.parents[1]/'Showcase'/'Beacon'
folder.mkdir(parents=True,exist_ok=True)
(folder/'宝光追猎复盘.html').write_text((root/'scope.html').read_text(encoding='utf-8').replace('/*LOGS*/',json.dumps(data,separators=(',',':'))),encoding='utf-8')
