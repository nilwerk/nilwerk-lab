import re, math, sys
src = open(sys.argv[1]).read()
def blocks(text, key):
    out=[]; i=0
    while True:
        m = re.compile(r'\(' + key + r'[\s)]').search(text, i)
        if not m: break
        j = m.start()
        depth=0; k=j
        while k < len(text):
            c=text[k]
            if c=='(': depth+=1
            elif c==')':
                depth-=1
                if depth==0: break
            elif c=='"':
                k=text.find('"',k+1)
            k+=1
        out.append(text[j:k+1]); i=k+1
    return out
def num(v): return float(v)
# board outline from Edge.Cuts
xs=[];ys=[]
for g in blocks(src,'gr_line')+blocks(src,'gr_rect'):
    if 'Edge.Cuts' in g:
        for x,y in re.findall(r'\((?:start|end) ([\d.\-]+) ([\d.\-]+)\)', g):
            xs.append(num(x)); ys.append(num(y))
minx,maxx,miny,maxy = min(xs),max(xs),min(ys),max(ys)
print('outline', minx,maxx,miny,maxy, file=sys.stderr)
pads=[]
for fp in blocks(src,'footprint'):
    m=re.search(r'\(at ([\d.\-]+) ([\d.\-]+)(?: ([\d.\-]+))?\)', fp[:400])
    if not m: continue
    fx,fy=num(m.group(1)),num(m.group(2)); rot=num(m.group(3) or 0)
    ref=re.search(r'\(property "Reference" "([^"]+)"', fp)
    ref=ref.group(1) if ref else '?'
    layer=re.search(r'\(layer "([^"]+)"', fp).group(1)
    for pd in blocks(fp,'pad'):
        num_=re.match(r'\(pad "([^"]*)"', pd)
        pn=num_.group(1) if num_ else '?'
        pm=re.search(r'\(at ([\d.\-]+) ([\d.\-]+)(?: ([\d.\-]+))?\)', pd)
        px,py=num(pm.group(1)),num(pm.group(2))
        sz=re.search(r'\(size ([\d.\-]+) ([\d.\-]+)\)', pd)
        sw,sh=(num(sz.group(1)),num(sz.group(2))) if sz else (0.3,0.3)
        nm=re.search(r'\(net "([^"]*)"', pd)
        net=nm.group(1) if nm else ''
        a=math.radians(rot)
        X=fx+px*math.cos(a)-py*math.sin(a)
        Y=fy+px*math.sin(a)+py*math.cos(a)
        pads.append(dict(ref=ref,pad=pn,x=X,y=Y,w=sw,h=sh,net=net,layer=layer,
                         thru='thru_hole' in pd))
print('pads', len(pads), file=sys.stderr)
import json
json.dump(dict(outline=[minx,maxx,miny,maxy],pads=pads), open('pads.json','w'))
