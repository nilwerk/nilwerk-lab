# Ad hoc check: BOM and CPL vs plant_buddy.kicad_pcb (run from sensor-pcb/: python3 jlcpcb/check_bom_cpl.py plant_buddy.kicad_pcb bom_jlcpcb.csv cpl_jlcpcb.csv)
# Pure Python, no KiCad needed. Checks designators, quantities and CPL position/rotation/side against the board.
import re, sys, csv
PCB = sys.argv[1]; BOM = sys.argv[2]; CPL = sys.argv[3]
src = open(PCB, encoding='utf-8').read()

def block_at(text, i):
    # text[i] == '('; return end index (exclusive) of balanced block
    depth = 0; k = i
    while k < len(text):
        c = text[k]
        if c == '"':
            k = text.find('"', k + 1)
        elif c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
            if depth == 0:
                return k + 1
        k += 1
    raise ValueError('unbalanced')

fps = []
for m in re.finditer(r'\n\t\(footprint "', src):
    i = m.start() + 1
    end = block_at(src, i)
    fps.append(src[i:end])

rows = []
for fp in fps:
    ref = re.search(r'\(property "Reference" "([^"]+)"', fp).group(1)
    layer = re.search(r'\(layer "([^"]+)"', fp).group(1)
    at = re.search(r'\(at ([\-\d.]+) ([\-\d.]+)(?: ([\-\d.]+))?\)', fp)
    x, y, rot = float(at.group(1)), float(at.group(2)), float(at.group(3) or 0)
    val = re.search(r'\(property "Value" "([^"]*)"', fp).group(1)
    attr = re.search(r'\(attr ([^)]*)\)', fp).group(1).split()
    rows.append(dict(ref=ref, layer=layer, x=x, y=y, rot=rot, val=val,
                     excl_bom='exclude_from_bom' in attr, dnp='dnp' in attr))

print('footprints on board:', len(rows))
for r in rows:
    if r['excl_bom'] or r['dnp'] or not re.match(r'^(U|R|C|L|D|Q|SW|TH|Y|BT|TP|FD)\d', r['ref']):
        print('  not-placed/excluded:', r['ref'], 'exclude_from_bom' if r['excl_bom'] else '', 'dnp' if r['dnp'] else '', r['val'])

placed = {r['ref'] for r in rows if not r['excl_bom'] and not r['dnp'] and not re.match(r'^(TP|FD)\d', r['ref'])}
print('placed (board, not DNP, not excluded, not TP/FD):', len(placed))

bom_refs = []; bom_qty = 0
with open(BOM, encoding='utf-8') as f:
    for row in csv.DictReader(f):
        refs = [s.strip() for s in row['Designator'].split(',')]
        bom_refs += refs
        if int(row['Quantity']) != len(refs):
            print('  QTY MISMATCH', row['Designator'], row['Quantity'])
        bom_qty += int(row['Quantity'])
print('BOM lines:', sum(1 for _ in open(BOM, encoding='utf-8')) - 1, ' designators:', len(bom_refs), ' qty sum:', bom_qty)
print('  BOM dupes:', len(bom_refs) - len(set(bom_refs)))
bom = set(bom_refs)

cpl = {}
with open(CPL, encoding='utf-8') as f:
    for row in csv.DictReader(f):
        cpl[row['Designator']] = row
print('CPL rows:', len(cpl))

print('BOM - placed:', sorted(bom - placed), ' placed - BOM:', sorted(placed - bom))
print('CPL - placed:', sorted(set(cpl) - placed), ' placed - CPL:', sorted(placed - set(cpl)))
print('BOM == CPL designators:', bom == set(cpl))

bad = 0
byref = {r['ref']: r for r in rows}
for ref, c in sorted(cpl.items()):
    b = byref.get(ref)
    if b is None:
        print('  CPL ref not on board:', ref); bad += 1; continue
    mx = float(c['Mid X'].replace('mm', '')); my = float(c['Mid Y'].replace('mm', ''))
    crot = float(c['Rotation'])
    layer = 'Bottom' if b['layer'] == 'B.Cu' else 'Top'
    issues = []
    if abs(mx - b['x']) > 0.0005: issues.append(f"X {mx} vs {b['x']}")
    if abs(my - (80 - b['y'])) > 0.0005: issues.append(f"Y {my} vs {80 - b['y']:.4f}")
    if abs((crot - b['rot'] + 180) % 360 - 180) > 0.01: issues.append(f"rot {crot} vs {b['rot']}")
    if c['Layer'] != layer: issues.append(f"layer {c['Layer']} vs board {b['layer']}")
    if issues:
        bad += 1; print('  CPL mismatch', ref, issues)
print('CPL rows with mismatch vs board:', bad)
