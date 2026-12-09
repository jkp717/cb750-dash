import re,sys,json
t=open(sys.argv[1],encoding='utf-8').read(); t=t[t.index('(nets'):]
got={}
for blk in re.split(r'\n\t\t\(net\n',t)[1:]:
    name=re.search(r'\(name "([^"]*)"\)',blk).group(1).split('/')[-1]
    for r,p in re.findall(r'\(ref "([^"]*)"\)\s*\(pin "([^"]*)"\)',blk):
        if not r.startswith('#'): got[f'{r}.{p}']=name
want=json.load(open(sys.argv[2]))
bad=[(k,v,got.get(k)) for k,v in want.items() if v is not None and got.get(k)!=v]
extra=[k for k in got if k not in want]
print(f'{len(want)} pins intended, {len(got)} in netlist, {len(bad)} mismatches, {len(extra)} unexpected')
for b in bad[:30]: print('  MISMATCH',b)
# nets with a single pin
cnt={}
for k,v in got.items(): cnt.setdefault(v,[]).append(k)
print('single-pin nets:',{n:p for n,p in cnt.items() if len(p)==1})
