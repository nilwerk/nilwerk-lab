import json, html, sys
# usage: python3 draw_sensor_pcb.py [top|bottom]   (default top; reads pads.json from render_pcb.py)
SIDE = sys.argv[1] if len(sys.argv) > 1 else 'top'
assert SIDE in ('top', 'bottom'), SIDE
TOP = SIDE == 'top'
d = json.load(open('pads.json'))
minx, maxx, miny, maxy = d['outline']
S = 9.0            # px per mm
M = 40
W = int((maxx-minx)*S) + 2*M + 330
H = int((maxy-miny)*S) + 2*M + 40
def X(x): return M + (x-minx)*S
def Y(y): return M + 40 + (y-miny)*S
# bottom view is seen from below: mirror x so the board reads correctly
for p in d['pads']:
    p['xv'] = p['x'] if TOP else (minx + maxx - p['x'])
# a pad is drawn on this side's copper, or if it is a through-hole pad (any side)
pads = [p for p in d['pads'] if p['thru'] or p['layer'] == ('F.Cu' if TOP else 'B.Cu')]
colors = {'/GND':'#2d6a2d','/VBAT':'#d9302c','/TIO':'#16a085','/TCK':'#b08500','/RST':'#8e44ad',
          '/USB_DP':'#555','/USB_DM':'#555','/UART_TX':'#2e86c1','/UART_RX':'#2e86c1','/BTN':'#e67e22'}
out = []
out.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" font-family="Helvetica,Arial,sans-serif">')
out.append(f'<rect width="{W}" height="{H}" fill="#ffffff"/>')
title = 'top view' if TOP else 'bottom view, mirrored'
out.append(f'<text x="{M}" y="26" font-size="16" font-weight="bold" fill="#111">V2 sensor board, {title} (from plant_buddy.kicad_pcb, main)</text>')
out.append(f'<text x="{M}" y="{H-10}" font-size="11" fill="#555">Render of pads and outline only, not a photo. Component bodies, silkscreen and solder paste are not drawn.</text>')
# board outline
out.append(f'<rect x="{X(minx)}" y="{Y(miny)}" width="{(maxx-minx)*S}" height="{(maxy-miny)*S}" fill="#e9f4e9" stroke="#2d6a2d" stroke-width="2"/>')
if TOP:
    # antenna keep-out (from README / report: y -1 to 6.6 on the feed side)
    out.append(f'<rect x="{X(minx)}" y="{Y(miny)}" width="{(maxx-minx)*S}" height="{7.6*S}" fill="none" stroke="#999" stroke-dasharray="4 3"/>')
    out.append(f'<text x="{X(maxx)+6}" y="{Y(3)}" font-size="11" fill="#777">antenna keep-out</text>')
# pads of this side
for p in pads:
    w, h = max(p['w'], 0.25), max(p['h'], 0.25)
    col = colors.get(p['net'], '#c9a227' if p['ref'] == 'U1' else '#8a8a8a')
    if p['ref'].startswith('TP'): col = '#ffd54a'
    out.append(f'<rect x="{X(p["xv"]-w/2):.1f}" y="{Y(p["y"]-h/2):.1f}" width="{w*S:.1f}" height="{h*S:.1f}" fill="{col}" stroke="#333" stroke-width="0.4"/>')
# chip label
u1 = [p for p in d['pads'] if p['ref'] == 'U1']
if u1 and TOP:
    cx = sum(p['xv'] for p in u1)/len(u1); cy = sum(p['y'] for p in u1)/len(u1)
    out.append(f'<text x="{X(cx)}" y="{Y(cy)}" font-size="11" text-anchor="middle" fill="#111">U1 CH571F</text>')
# test pads are listed in a legend (per-pad labels overlap at this pitch)
tps = sorted([p for p in pads if p['ref'].startswith('TP')], key=lambda p: int(p['ref'][2:]))
# battery holder label (bottom)
bt = [p for p in pads if p['ref'] == 'BT1']
if bt:
    cx = sum(p['xv'] for p in bt)/len(bt); cy = sum(p['y'] for p in bt)/len(bt)
    out.append(f'<text x="{X(cx)}" y="{Y(cy)}" font-size="11" text-anchor="middle" fill="#111">BT1 CR2032</text>')
if not TOP:
    px = X(maxx)+60
    out.append(f'<text x="{px:.0f}" y="{M+40}" font-size="13" font-weight="bold" fill="#111">Bottom pads</text>')
    for i, p in enumerate(tps):
        n = (p['net'] or '-').lstrip('/')
        out.append(f'<text x="{px:.0f}" y="{M+62+i*15}" font-size="11" fill="#111">{p["ref"]:<5} {html.escape(n)}</text>')
if TOP:
    # right-hand panel: pin table for the chip
    px = X(maxx)+60
    out.append(f'<text x="{px:.0f}" y="{M+40}" font-size="13" font-weight="bold" fill="#111">U1 CH571F pin to net</text>')
    rows = []
    for p in sorted([p for p in d['pads'] if p['ref']=='U1' and p['pad'].isdigit()], key=lambda p:int(p['pad'])):
        n = p['net'] or '-'
        if n.startswith('unconnected'): n = 'not used'
        rows.append((p['pad'], n.lstrip('/')))
    seen_pins = {}
    for pin, n in rows:
        seen_pins.setdefault(pin, n)
    for i,(pin,n) in enumerate(sorted(seen_pins.items(), key=lambda t:int(t[0]))):
        y = M + 62 + i*15
        out.append(f'<text x="{px:.0f}" y="{y}" font-size="11" fill="#111">pin {pin:>2}  {html.escape(n)}</text>')
out.append('</svg>')
name = f'sensor_pcb_{SIDE}.svg'
open(name,'w').write('\n'.join(out))
print('wrote', name, W, H, len(pads), 'pads')
