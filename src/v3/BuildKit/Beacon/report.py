import csv,sys,statistics as s
rows=list(csv.DictReader(open(sys.argv[1],encoding='utf-8-sig')))
print('scenario mode   n close hit front cut angle dead stolen escaped first(s/capped)')
for key in ['0','1','2','3','4','5','6','solo','all']:
 for mode in '012345':
    group=[r for r in rows if r['mode']==mode and (r['scenario']==key or key=='all' or key=='solo' and r['scenario'] in '0123')]
    if not group:continue
    counts=[sum(int(r[k])>=(1 if k in ['angled','dead','stolen','escape'] else 0) for r in group) for k in ['close','hit','front','cut','angled','dead','stolen','escape']]
    times=[int(r['hit'])/60 if int(r['hit'])>=0 else (54 if r['scenario']=='6' else 27) for r in group]
    print(f'{key:8} {mode:4} {len(group):4}',*(f'{x:4}' for x in counts),f'{s.mean(times):.2f}')
