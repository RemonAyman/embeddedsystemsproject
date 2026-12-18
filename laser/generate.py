"""
Smart Home model - parametric laser-cut file generator (v3: 80 x 50 cm wooden base board).

The base is an ordinary wooden board 800 x 500 mm (cut by a carpenter, NOT laser),
raised on 4 feet of about 30 mm so the wires run underneath it.
Everything on top of it is laser-cut from 3 mm MDF (+ one clear acrylic cover).

Outputs (in ./out):
  sheet_N.svg              -> MDF sheets for the laser shop (red = cut, blue = engrave)
  acrylic_sheet_1.svg      -> clear acrylic 3 mm (console cover)
  *_preview.svg            -> same sheets with part names (reference only, do NOT cut)
  layout_plan.svg          -> top view of the 80 x 50 board + where to drill each wire hole

Usage:
  python generate.py                # 3.0 mm MDF, 0.1 mm kerf, 600x400 bed
  python generate.py -t 2.8 -k 0.15 --sheet 900x600 --tank 85x110
"""
import argparse
import os

from shapely.geometry import box, Point, Polygon
from shapely.ops import unary_union
from shapely import affinity

ap = argparse.ArgumentParser()
ap.add_argument("-t", "--thickness", type=float, default=3.0, help="measured MDF thickness")
ap.add_argument("-k", "--kerf", type=float, default=0.1, help="laser kerf (total width)")
ap.add_argument("--sheet", default="600x400", help="laser bed / sheet size WxH")
ap.add_argument("--tank", default="85x110", help="water tank container size WxD (for its lid)")
args = ap.parse_args()

T = args.thickness
KERF = args.kerf
SW, SH = (float(v) for v in args.sheet.lower().split("x"))
TKW, TKD = (float(v) for v in args.tank.lower().split("x"))
FINGER = 15.0

# ---------------- layout on the 800 x 500 board (x right, y back, origin front-left) ----------------
BL, BW = 800.0, 500.0
HX, HY, HL, HW, HH = 20.0, 165.0, 440.0, 325.0, 120.0   # house footprint and wall height
IH = HH - T                                             # interior walls (roof locators sit on top)
W1X, W2X, W3Y = 200.0, 283.0, 175.0                     # corridor walls (house x) and kitchen/bath wall (house y)
CX, CY, CL, CD, CH = 480.0, 10.0, 310.0, 160.0, 45.0    # console position and size
YX, YY, YL, YD = 225.0, 8.0, 76.0, 152.0                # front path plate
BEDX, BEDY, BEDL, BEDD, BEDH = 490.0, 320.0, 200.0, 160.0, 60.0
TANKX, TANKY = 705.0, 330.0


def cells(a, b):
    span = b - a
    n = max(3, int(round(span / FINGER)))
    if n % 2 == 0:
        n += 1
    s = span / n
    return [(a + i * s, a + (i + 1) * s, i) for i in range(n)]


def fingers(poly, w, h, edge, kind, a, b):
    cuts = []
    for s, e, i in cells(a, b):
        rec = (i % 2 == 1) if kind == "A" else (i % 2 == 0)
        if not rec:
            continue
        cuts.append({"bottom": box(s, -1, e, T), "top": box(s, h - T, e, h + 1),
                     "left": box(-1, s, T, e), "right": box(w - T, s, w + 1, e)}[edge])
    return poly.difference(unary_union(cuts)) if cuts else poly


def cut_corners(poly, w, h):
    return poly.difference(unary_union([box(-1, -1, T, T), box(w - T, -1, w + 1, T),
                                        box(-1, h - T, T, h + 1), box(w - T, h - T, w + 1, h + 1)]))


def tabs(poly, centers, width, side="bottom", h=0):
    add = [box(c - width / 2, -T, c + width / 2, 0.5) if side == "bottom" else
           box(c - width / 2, h - 0.5, c + width / 2, h + T) for c in centers]
    return unary_union([poly] + add)


def circ(x, y, d):
    return Point(x, y).buffer(d / 2, quad_segs=24)


def rect_c(x, y, w, h):
    return box(x - w / 2, y - h / 2, x + w / 2, y + h / 2)


def m3_grid(x0, y0, x1, y1, step=25):
    out, x = [], x0
    while x <= x1:
        y = y0
        while y <= y1:
            out.append(circ(x, y, 3.2))
            y += step
        x += step
    return out


def plate(w, h):
    p = box(0, 0, w, h)
    for e, ln in (("bottom", w), ("top", w), ("left", h), ("right", h)):
        p = fingers(p, w, h, e, "A", T, ln - T)
    return p


def side_panel(w, h, lr_kind, tb_kind):
    p = cut_corners(box(0, 0, w, h), w, h)
    for e in ("bottom", "top"):
        p = fingers(p, w, h, e, tb_kind, T, w - T)
    for e in ("left", "right"):
        p = fingers(p, w, h, e, lr_kind, T, h - T)
    return p


class Part:
    def __init__(self, name, geom, engrave=None, texts=None, mat="mdf"):
        self.name, self.geom, self.mat = name, geom, mat
        self.engrave = engrave or []
        self.texts = texts or []


parts = []
DRILL = []          # (label, x, y, diameter) on the wooden board


# ================= HOUSE =================
# --- floor plate (house coordinates, 440 x 325): wall slots + wire holes ---
FRONT_TABS = (40, 120, 190, 300, 400)
SIDE_TABS = (50, 162.5, 275)
IW_LEN = HW - 2 * T                      # 319
IW_TABS = (25, IW_LEN / 2, IW_LEN - 25)
W3_LEN = W1X - T                         # 197
W3_TABS = (30, W3_LEN - 30)
fp = box(0, 0, HL, HW)
sl = []
for c in FRONT_TABS:
    sl += [box(c - 10, 0, c + 10, T), box(HL - c - 10, HW - T, HL - c + 10, HW)]
for c in SIDE_TABS:
    sl += [box(0, c - 10, T, c + 10), box(HL - T, c - 10, HL, c + 10)]
for wx in (W1X, W2X):
    for c in IW_TABS:
        sl.append(box(wx, T + c - 10, wx + T, T + c + 10))
for c in W3_TABS:
    sl.append(box(T + c - 8, W3Y, T + c + 8, W3Y + T))
HOLES = [("gas sensor MQ-5", 50, 60, 8), ("gas valve servo", 130, 110, 8), ("water leak sensor", 105, 240, 8),
         ("water valve servo", 110, 310, 8), ("PIR", 243, 312, 8), ("corridor LED (W1)", 192, 162.5, 6),
         ("corridor LED (W2)", 294, 162.5, 6), ("living room spare", 360, 150, 8)]
for lab, x, y, d in HOLES:
    sl.append(circ(x, y, d))
    DRILL.append((lab, HX + x, HY + y, 10 if d >= 8 else 8))
fp = fp.difference(unary_union(sl))
room_eng = [box(T, T, W1X, W3Y).exterior, box(T, W3Y + T, W1X, HW - T).exterior,
            box(W1X + T, T, W2X, HW - T).exterior, box(W2X + T, T, HL - T, HW - T).exterior]
parts.append(Part("H0 HOUSE FLOOR PLATE", fp, engrave=room_eng,
                  texts=[(100, 30, "KITCHEN", 8), (100, 300, "BATH", 8), (243, 30, "CORRIDOR", 6),
                         (360, 30, "LIVING", 8), (220, 6, "FRONT", 5)]))


def outer_wall(w, kind, centers, extra, texts=None):
    p = box(0, 0, w, HH)
    p = fingers(p, w, HH, "left", kind, 0, HH)
    p = fingers(p, w, HH, "right", kind, 0, HH)
    p = tabs(p, centers, 20, "bottom")
    return p.difference(unary_union(extra))


# front wall seen from outside: x = house x
parts.append(Part("H1 FRONT WALL", outer_wall(HL, "A", FRONT_TABS, [
    box(225, -5, 261, 80), box(50, 55, 150, 95), box(320, 55, 410, 95)]), texts=[(30, 108, "KITCHEN END", 5)]))
# back wall seen from outside: x_out = 440 - house x
parts.append(Part("H2 BACK WALL", outer_wall(HL, "A", FRONT_TABS, [
    box(HL - 140, 55, HL - 60, 95), box(HL - 400, 55, HL - 330, 95),
    circ(HL - 229, 60, 2.2), circ(HL - 257, 60, 2.2)]), texts=[(HL - 30, 108, "BATH END", 5)]))
# side walls: windows symmetric so orientation cannot be wrong
parts.append(Part("H3 LEFT WALL", outer_wall(HW, "B", SIDE_TABS, [box(45, 55, 125, 95), box(200, 55, 280, 95)])))
parts.append(Part("H4 RIGHT WALL", outer_wall(HW, "B", SIDE_TABS, [box(122.5, 55, 202.5, 95)])))
for nm in ("H5 CORRIDOR WALL W1", "H6 CORRIDOR WALL W2"):
    p = tabs(box(0, 0, IW_LEN, IH), IW_TABS, 20)
    p = p.difference(unary_union([box(60, -5, 95, 80), box(IW_LEN - 95, -5, IW_LEN - 60, 80),
                                  circ(IW_LEN / 2, 105, 5.2)]))
    parts.append(Part(nm, p))
parts.append(Part("H7 KITCHEN-BATH WALL W3", tabs(box(0, 0, W3_LEN, IH), W3_TABS, 16)))
parts.append(Part("H8 ROOF (MDF or clear acrylic)", box(0, 0, HL + 10, HW + 10)))
for i in range(2):
    parts.append(Part(f"H9 ROOF LOCATOR LONG {i+1}", box(0, 0, HL - 2 * T - 0.4, 8)))
    parts.append(Part(f"H10 ROOF LOCATOR SHORT {i+1}", box(0, 0, HW - 2 * T - 0.4 - 16, 8)))

# kitchen stove 50 x 42 x 30
burners = []
for bx_, by_ in ((12, 11), (38, 11), (12, 31), (38, 31)):
    burners += [circ(bx_, by_, 13).exterior, circ(bx_, by_, 6).exterior]
parts.append(Part("K1 STOVE TOP", box(0, 0, 50, 42), engrave=burners))
parts.append(Part("K2 STOVE FRONT", box(0, 0, 44, 27),
                  engrave=[box(6, 3, 38, 17).exterior] + [circ(x, 22, 4).exterior for x in (9, 18, 26, 35)]))
parts.append(Part("K3 STOVE BACK", box(0, 0, 44, 27)))
for i in range(2):
    parts.append(Part(f"K{4+i} STOVE SIDE", box(0, 0, 42, 27)))

# bathroom wall-hung sink
parts.append(Part("B1 SINK TOP", box(0, 0, 50, 29).difference(unary_union([circ(23, 13, 20), circ(39, 24, 4)]))))
parts.append(Part("B2 SINK BACK PLATE", box(0, 0, 50, 45)))
for i in range(2):
    parts.append(Part(f"B{3+i} SINK BRACKET", Polygon([(0, 0), (22, 0), (0, 22)])))

# servo stands (one in the kitchen, one in the bathroom): SG90 hangs by its tabs in the cut-out
for i, room in enumerate(("GAS", "WATER")):
    top = box(0, 0, 40, 20).difference(unary_union([rect_c(20, 10, 23.2, 12.6), circ(20 - 13.8, 10, 2.0),
                                                    circ(20 + 13.8, 10, 2.0)]))
    parts.append(Part(f"S{i*3+1} {room} SERVO STAND TOP", top))
    for j in range(2):
        parts.append(Part(f"S{i*3+2+j} {room} SERVO STAND LEG", box(0, 0, 20, 16)))
lever = unary_union([box(4, 0, 36, 8), circ(4, 4, 8), circ(36, 4, 8)]).difference(circ(4, 4, 2.0))
parts.append(Part("G5 GAS VALVE HANDLE", lever))
parts.append(Part("G6 WATER VALVE HANDLE", lever))

# ================= FRONT YARD =================
POSTS_L = [(13, 37), (13, 112), (63, 37), (63, 112)]          # on the path plate (local)
yp = box(0, 0, YL, YD)
yh = []
for px, py in POSTS_L:
    yh.append(box(px - T / 2, py - 4, px + T / 2, py + 4))
    hx = px - 7 if px < YL / 2 else px + 7
    yh.append(circ(hx, py, 4))
    DRILL.append(("lamp post wire", YX + hx, YY + py, 6))
yp = yp.difference(unary_union(yh))
stones = [box(26, y, 50, y + 12).exterior for y in range(4, int(YD) - 10, 22)]
parts.append(Part("Y1 FRONT PATH PLATE", yp, engrave=stones, texts=[(38, YD - 6, "DOOR", 5)]))
for i in range(4):
    post = unary_union([box(-6, 0, 6, 66.5), box(-12, 66, 12, 80), box(-4, -T, 4, 0.5)])
    parts.append(Part(f"G{i+1} LAMP POST", post.difference(circ(0, 73, 5.2))))

# ================= GARDEN =================
parts.append(Part("R1 RAISED BED FRONT", box(0, 0, BEDL, BEDH)))
parts.append(Part("R2 RAISED BED BACK", box(0, 0, BEDL, BEDH)))
for i in range(2):
    parts.append(Part(f"R{3+i} RAISED BED SIDE", box(0, 0, BEDD - 2 * T, BEDH)))


def fence(length):
    shapes = [box(0, 0, length, 6), box(0, 18, length, 22)]
    x = 2.0
    while x + 6 <= length - 1:
        shapes += [box(x, 0, x + 6, 28.5), Polygon([(x, 28), (x + 6, 28), (x + 3, 33)])]
        x += 10
    return unary_union(shapes)


parts.append(Part("G7 FENCE FRONT", fence(222)))
parts.append(Part("G8 FENCE LEFT", fence(185)))
for i in range(3):
    stake = Polygon([(0, 8), (9, 0), (18, 8), (18, 52), (0, 52)]).difference(box(4.9, 43, 13.1, 53))
    parts.append(Part(f"G{9+i} DRIP-LINE STAKE", stake))
lw, lh = TKW + 16, TKD + 16
tank_lid = box(0, 0, lw, lh).difference(unary_union([circ(lw / 2, lh / 2 + 10, 10), box(lw - 10, lh / 2 - 4, lw + 1, lh / 2 + 4)]))
parts.append(Part("G12 TANK LID", tank_lid, texts=[(lw / 2, lh / 2 - 15, "WATER TANK", 7)]))
DRILL += [("soil sensor wire", 482, 470, 10), ("pump wire", 697, 455, 10), ("LDR (sits in the hole)", 785, 485, 5)]

# ================= CONSOLE 310 x 160 x 45 (front-right corner) =================
# top plate: y = 0 is the FRONT edge, y = 160 the back
WIN = (15.0, 75.0, 295.0, 150.0)
LID_HOLES = [(12, 72), (298, 72), (12, 153), (298, 153)]
LCD_C = (70.0, 35.0)
LED_X = [132, 152, 172, 192, 212]
LED_TXT = ["OK", "GAS", "H2O", "PUMP", "AWAY"]
BTN, ROCK, BUZ = (250.0, 38.0), (290.0, 38.0), (172.0, 16.0)
ct = plate(CL, CD)
ch = [box(*WIN)] + [circ(x, y, 3.2) for x, y in LID_HOLES] + [rect_c(*LCD_C, 72, 25)]
ch += [circ(LCD_C[0] + dx, LCD_C[1] + dy, 3.2) for dx in (-37.5, 37.5) for dy in (-15.5, 15.5)]
ch += [circ(x, 46, 5.2) for x in LED_X] + [circ(*BTN, 16.2), rect_c(*ROCK, 17.0, 11.6)]
ch += [circ(*BUZ, 2.2)] + [circ(BUZ[0] + 5 * dx, BUZ[1] + 5 * dy, 2.2)
                           for dx, dy in ((1, 0), (-1, 0), (.5, .87), (-.5, .87), (.5, -.87), (-.5, -.87))]
ct = ct.difference(unary_union(ch))
ctxt = [(x, 33.5, s, 4) for x, s in zip(LED_X, LED_TXT)] + [(BTN[0], 22, "MODE", 4), (ROCK[0], 24, "POWER", 4),
                                                           (LCD_C[0], 14, "STATUS", 4), (155, 60, "SMART HOME CONTROLLER", 6)]
parts.append(Part("C1 CONSOLE TOP", ct, texts=ctxt))
CABLE_L = (155.0, 110.0)
cb = plate(CL, CD).difference(unary_union(m3_grid(25, 80, 285, 145) + [circ(*CABLE_L, 25)]))
parts.append(Part("C2 CONSOLE BOTTOM", cb, texts=[(155, 40, "CONSOLE BOTTOM - INSIDE UP, FRONT EDGE HERE", 5)]))
DRILL.append(("console cable hole", CX + CABLE_L[0], CY + CABLE_L[1], 25))
parts.append(Part("C3 CONSOLE FRONT", side_panel(CL, CH, "A", "B")))
parts.append(Part("C4 CONSOLE BACK", side_panel(CL, CH, "A", "B")))
parts.append(Part("C5 CONSOLE LEFT", side_panel(CD, CH, "B", "B")))
cr = side_panel(CD, CH, "B", "B").difference(unary_union([circ(35, 22, 11), rect_c(99, 22, 18, 10)]))
parts.append(Part("C6 CONSOLE RIGHT (DC + ISP)", cr, texts=[(35, 8, "DC 5V", 4), (99, 8, "ISP", 4), (10, 38, "FRONT", 4)]))
lid = box(0, 0, 294, 89).difference(unary_union([circ(4, 4, 3.4), circ(290, 4, 3.4), circ(4, 85, 3.4), circ(290, 85, 3.4)]))
parts.append(Part("A1 CONSOLE COVER (clear acrylic)", lid, mat="acrylic"))

# fit-test coupons (cut these FIRST)
c1 = fingers(box(0, 0, 60, 30), 60, 30, "top", "A", 0, 60).difference(rect_c(30, 12, 20, T))
c2 = tabs(fingers(box(0, 0, 60, 30), 60, 30, "top", "B", 0, 60), (30,), 20)
parts.append(Part("T1 TEST COUPON A", c1, texts=[(30, 4, "A", 4)]))
parts.append(Part("T2 TEST COUPON B", c2, texts=[(30, 8, "B", 4)]))

# ================= kerf + checks =================
for p in parts:
    g = p.geom.buffer(KERF / 2, join_style="mitre")
    if g.geom_type != "Polygon":
        raise SystemExit(f"{p.name}: geometry is {g.geom_type} (broken part)")
    p.geom = g
    minx, miny, maxx, maxy = g.bounds
    p.w, p.h = maxx - minx, maxy - miny

# ================= packing (guillotine) =================
MARGIN, GAP = 5.0, 4.0


def try_place(sheet, p):
    best = None
    for idx, (fx, fy, fw, fh) in enumerate(sheet["free"]):
        for rot in (False, True):
            pw, ph = (p.h, p.w) if rot else (p.w, p.h)
            if pw <= fw and ph <= fh:
                score = min(fw - pw, fh - ph)
                if best is None or score < best[0]:
                    best = (score, idx, rot, pw, ph)
    if not best:
        return False
    _, idx, rot, pw, ph = best
    fx, fy, fw, fh = sheet["free"].pop(idx)
    sheet["placed"].append((p, fx, fy, rot))
    pw2, ph2 = pw + GAP, ph + GAP
    if fw - pw2 < fh - ph2:
        new = [(fx + pw2, fy, fw - pw2, ph2), (fx, fy + ph2, fw, fh - ph2)]
    else:
        new = [(fx + pw2, fy, fw - pw2, fh), (fx, fy + ph2, pw2, fh - ph2)]
    sheet["free"] += [r for r in new if r[2] > 5 and r[3] > 5]
    return True


def pack_once(plist):
    sheets = []
    for p in plist:
        if max(p.w, p.h) > max(SW, SH) - 2 * MARGIN or min(p.w, p.h) > min(SW, SH) - 2 * MARGIN:
            raise SystemExit(f"{p.name} ({p.w:.0f}x{p.h:.0f}) does not fit the {SW:.0f}x{SH:.0f} sheet")
        if not any(try_place(s, p) for s in sheets):
            s = {"free": [(MARGIN, MARGIN, SW - 2 * MARGIN, SH - 2 * MARGIN)], "placed": []}
            try_place(s, p)
            sheets.append(s)
    return sheets


def pack(plist):
    keys = [lambda q: -q.w * q.h, lambda q: -max(q.w, q.h), lambda q: -min(q.w, q.h),
            lambda q: -(q.w + q.h), lambda q: -q.h, lambda q: -q.w]
    best = None
    for k in keys:
        s = pack_once(sorted(plist, key=k))
        if best is None or len(s) < len(best):
            best = s
    return best


# ================= SVG export =================
def place_geom(g, p, x, y, rot):
    ref = p.geom
    if rot:
        g = affinity.rotate(g, 90, origin=(0, 0))
        ref = affinity.rotate(ref, 90, origin=(0, 0))
    g = affinity.scale(g, 1, -1, origin=(0, 0))
    ref = affinity.scale(ref, 1, -1, origin=(0, 0))
    minx, miny, _, _ = ref.bounds
    return affinity.translate(g, x - minx, y - miny)


def ring_d(coords):
    return "M" + " L".join(f"{a:.3f},{b:.3f}" for a, b in coords) + " Z"


def geom_d(g):
    if g.geom_type == "Polygon":
        return " ".join([ring_d(g.exterior.coords)] + [ring_d(r.coords) for r in g.interiors])
    if g.geom_type in ("LineString", "LinearRing"):
        return "M" + " L".join(f"{a:.3f},{b:.3f}" for a, b in g.coords)
    return " ".join(geom_d(x) for x in getattr(g, "geoms", []))


os.makedirs("out", exist_ok=True)
for f in os.listdir("out"):
    if f.startswith(("sheet_", "acrylic_")):
        os.remove(os.path.join("out", f))

CUT = 'fill="none" stroke="#FF0000" stroke-width="0.1"'
ENG = 'fill="none" stroke="#0000FF" stroke-width="0.1"'


def write_sheets(sheets, prefix, label):
    for n, s in enumerate(sheets, 1):
        body, labels = [], []
        for p, x, y, rot in s["placed"]:
            g = place_geom(p.geom, p, x, y, rot)
            body.append(f'<path {CUT} d="{geom_d(g)}"/>')
            for e in p.engrave:
                body.append(f'<path {ENG} d="{geom_d(place_geom(e, p, x, y, rot))}"/>')
            for tx, ty, txt, sz in p.texts:
                pt = place_geom(Point(tx, ty), p, x, y, rot)
                r = -90 if rot else 0
                body.append(f'<text x="0" y="0" transform="translate({pt.x:.2f},{pt.y:.2f}) rotate({r})" '
                            f'font-family="Arial" font-size="{sz}" text-anchor="middle" dominant-baseline="middle" '
                            f'fill="#0000FF">{txt}</text>')
            c = g.centroid if g.contains(g.centroid) else g.representative_point()
            fs = 7 if min(p.w, p.h) > 30 else 4
            labels.append(f'<text x="{c.x:.1f}" y="{c.y:.1f}" font-family="Arial" font-size="{fs}" '
                          f'text-anchor="middle" fill="#008800">{p.name}</text>')
        head = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{SW:g}mm" height="{SH:g}mm" '
                f'viewBox="0 0 {SW:g} {SH:g}">')
        with open(f"out/{prefix}{n}.svg", "w", encoding="utf-8") as fh_:
            fh_.write(head + "\n".join(body) + "</svg>")
        phead = (f'<svg xmlns="http://www.w3.org/2000/svg" width="100%" viewBox="-2 -12 {SW+4:g} {SH+14:g}">'
                 f'<text x="0" y="-4" font-family="Arial" font-size="8" fill="#008800">{label} {n} - '
                 f'{SW:g} x {SH:g} mm - PREVIEW ONLY (send {prefix}{n}.svg to the shop)</text>'
                 f'<rect x="0" y="0" width="{SW:g}" height="{SH:g}" fill="#fff" stroke="#BBBBBB" stroke-width="0.3"/>')
        with open(f"out/{prefix}{n}_preview.svg", "w", encoding="utf-8") as fh_:
            fh_.write(phead + "\n".join(body + labels) + "</svg>")


def write_dxf(sheets, prefix):
    """R12 DXF per sheet: layer CUT (red) for outlines, ENGRAVE (blue) for engraving lines and text."""
    def poly(ring, layer, color):
        pts = list(ring.coords)
        out = ["0", "POLYLINE", "8", layer, "62", str(color), "66", "1", "70", "1" if pts[0] == pts[-1] else "0",
               "10", "0", "20", "0", "30", "0"]
        for x, y in (pts[:-1] if pts[0] == pts[-1] else pts):
            out += ["0", "VERTEX", "8", layer, "10", f"{x:.3f}", "20", f"{SH - y:.3f}", "30", "0"]
        return out + ["0", "SEQEND", "8", layer]

    for n, s in enumerate(sheets, 1):
        e = []
        for p, x, y, rot in s["placed"]:
            g = place_geom(p.geom, p, x, y, rot)
            for ring in [g.exterior] + list(g.interiors):
                e += poly(ring, "CUT", 1)
            for eg in p.engrave:
                eg2 = place_geom(eg, p, x, y, rot)
                e += poly(eg2 if eg2.geom_type != "Polygon" else eg2.exterior, "ENGRAVE", 5)
            for tx, ty, txt, sz in p.texts:
                pt = place_geom(Point(tx, ty), p, x, y, rot)
                e += ["0", "TEXT", "8", "ENGRAVE", "62", "5", "10", f"{pt.x:.3f}", "20", f"{SH - pt.y:.3f}", "30", "0",
                      "40", f"{sz * 0.7:.2f}", "1", txt, "50", "90" if rot else "0", "72", "1", "11", f"{pt.x:.3f}",
                      "21", f"{SH - pt.y:.3f}", "31", "0"]
        head = ["0", "SECTION", "2", "HEADER", "9", "$INSUNITS", "70", "4", "0", "ENDSEC",
                "0", "SECTION", "2", "TABLES", "0", "TABLE", "2", "LAYER", "70", "2",
                "0", "LAYER", "2", "CUT", "70", "0", "62", "1", "6", "CONTINUOUS",
                "0", "LAYER", "2", "ENGRAVE", "70", "0", "62", "5", "6", "CONTINUOUS", "0", "ENDTAB", "0", "ENDSEC",
                "0", "SECTION", "2", "ENTITIES"]
        with open(f"out/{prefix}{n}.dxf", "w", encoding="ascii", errors="replace") as fh_:
            fh_.write("\n".join(head + e + ["0", "ENDSEC", "0", "EOF"]) + "\n")


mdf_sheets = pack([p for p in parts if p.mat == "mdf"])
acr_sheets = pack([p for p in parts if p.mat == "acrylic"])
write_sheets(mdf_sheets, "sheet_", "MDF sheet")
write_dxf(mdf_sheets, "sheet_")
write_sheets(acr_sheets, "acrylic_sheet_", "ACRYLIC sheet")

# ================= layout plan: the board seen from above + drilling =================
S = 1.1
ox, oy = 50, 70


def X(v):
    return ox + v * S


def Y(v):
    return oy + (BW - v) * S


def r(x0, y0, x1, y1, st="#333", fill="none", sw=1.2, dash=None):
    d = f' stroke-dasharray="{dash}"' if dash else ""
    return (f'<rect x="{X(x0):.1f}" y="{Y(y1):.1f}" width="{(x1-x0)*S:.1f}" height="{(y1-y0)*S:.1f}" '
            f'fill="{fill}" stroke="{st}" stroke-width="{sw}"{d}/>')


def t(x, y, s, sz=10, col="#222", anchor="middle", bold=False):
    b = ' font-weight="bold"' if bold else ""
    return (f'<text x="{X(x):.1f}" y="{Y(y):.1f}" font-family="Arial" font-size="{sz}" fill="{col}" '
            f'text-anchor="{anchor}"{b}>{s}</text>')


def dim_h(x0, x1, y, lab):
    yy = Y(y)
    return (f'<line x1="{X(x0)}" y1="{yy}" x2="{X(x1)}" y2="{yy}" stroke="#c0392b" stroke-width="0.8" '
            f'marker-start="url(#a)" marker-end="url(#a)"/><text x="{(X(x0)+X(x1))/2}" y="{yy-4}" '
            f'font-family="Arial" font-size="10" fill="#c0392b" text-anchor="middle">{lab}</text>')


def dim_v(y0, y1, x, lab):
    xx = X(x)
    my = (Y(y0) + Y(y1)) / 2
    return (f'<line x1="{xx}" y1="{Y(y0)}" x2="{xx}" y2="{Y(y1)}" stroke="#c0392b" stroke-width="0.8" '
            f'marker-start="url(#a)" marker-end="url(#a)"/><text x="{xx-6}" y="{my}" font-family="Arial" '
            f'font-size="10" fill="#c0392b" text-anchor="middle" transform="rotate(-90 {xx-6} {my})">{lab}</text>')


g = [t(BL / 2, BW + 30, "WOODEN BOARD 800 x 500 mm (top view) - laser parts placement + wire holes to drill", 14, bold=True)]
g.append(r(0, 0, BL, BW, "#555", "#ecd9b4", 1.6))
g.append(t(BL / 2, BW + 12, "board on 4 feet (30 mm) - wires run underneath", 9, "#7a5a3a"))
# house
g.append(r(HX, HY, HX + HL, HY + HW, "#222", "#fdfdfd", 2))
for wx in (W1X, W2X):
    g.append(r(HX + wx, HY + T, HX + wx + T, HY + HW - T, "#222", "#222", 1))
g.append(r(HX + T, HY + W3Y, HX + W1X, HY + W3Y + T, "#222", "#222", 1))
g.append(r(HX + 225, HY - 1, HX + 261, HY + T + 1, "#ecd9b4", "#ecd9b4", 0))
g.append(t(HX + 100, HY + 90, "KITCHEN 19.7 x 17.2", 10, bold=True))
g.append(t(HX + 100, HY + 250, "BATH 19.7 x 14.4", 10, bold=True))
g.append(t(HX + 243, HY + 120, "CORRIDOR", 8, bold=True))
g.append(t(HX + 362, HY + 120, "LIVING", 10, bold=True))
# front yard + path plate
g.append(r(20, 8, 460, 162, "none", "#c5e1a5", 0))
g.append(r(YX, YY, YX + YL, YY + YD, "#7a5a3a", "#d7b98e", 1))
g.append(t(YX + YL / 2, YY + 80, "path", 8, "#5d4037"))
for px, py in POSTS_L:
    g.append(f'<circle cx="{X(YX+px):.1f}" cy="{Y(YY+py):.1f}" r="4" fill="#b7950b"/>')
g.append(t(YX - 6, YY + 75, "lamp posts", 8, "#b7950b", "end"))
# console
g.append(r(CX, CY, CX + CL, CY + CD, "#555", "#efe3d0", 1.4))
g.append(r(CX + WIN[0], CY + WIN[1], CX + WIN[2], CY + WIN[3], "#1a5276", "#d4e6f1", 1))
g.append(t(CX + CL / 2, CY + 115, "FARES board + drivers board (under acrylic)", 8, "#1a5276"))
g.append(t(CX + CL / 2, CY + 35, "LCD - LEDs - buzzer - MODE - POWER", 8, "#333"))
g.append(t(CX + CL + 6, CY + 40, "DC/ISP", 8, "#555", "start"))
# garden
g.append(r(478, 185, 795, 292, "none", "#c5e1a5", 0))
g.append(r(BEDX, BEDY, BEDX + BEDL, BEDY + BEDD, "#5d4037", "#c8a27a", 1.4))
g.append(t(BEDX + BEDL / 2, BEDY + 95, "RAISED BED 20 x 16", 9, "#3e2723", bold=True))
g.append(f'<line x1="{X(BEDX+10)}" y1="{Y(400)}" x2="{X(BEDX+BEDL+20)}" y2="{Y(400)}" stroke="#2471a3" stroke-width="2"/>')
g.append(t(BEDX + BEDL / 2, 408, "drip line", 8, "#2471a3"))
g.append(r(TANKX, TANKY, TANKX + 85, TANKY + 110, "#2471a3", "#aed6f1", 1.2))
g.append(t(TANKX + 42, TANKY + 50, "TANK", 9, "#1b4f72", bold=True))
g.append(r(478, 298, 700, 301, "#6e2c00", "#6e2c00", 1))
g.append(r(474, 305, 477, 490, "#6e2c00", "#6e2c00", 1))
# drill holes
rows = []
for i, (lab, x, y, d) in enumerate(DRILL, 1):
    g.append(f'<circle cx="{X(x):.1f}" cy="{Y(y):.1f}" r="{max(3, d * S / 2):.1f}" fill="#e74c3c" stroke="#7b241c"/>')
    g.append(f'<text x="{X(x)+6:.1f}" y="{Y(y)-5:.1f}" font-family="Arial" font-size="9" font-weight="bold" fill="#7b241c">{i}</text>')
    rows.append((i, lab, x, y, d))
# dimensions
g.append(dim_h(0, BL, -14, "800"))
g.append(dim_v(0, BW, -14, "500"))
g.append(dim_h(HX, HX + HL, HY + HW + 6, "house 440"))
g.append(dim_v(HY, HY + HW, HX + HL + 8, "325"))
g.append(dim_h(CX, CX + CL, 4, "console 310 x 160"))
# drill table
ty0 = oy + BW * S + 50
g.append(f'<text x="{ox}" y="{ty0}" font-family="Arial" font-size="13" font-weight="bold" fill="#222">'
         f'Holes to drill in the wooden board (X from the LEFT edge, Y from the FRONT edge, mm)</text>')
for k, (i, lab, x, y, d) in enumerate(rows):
    col, row = k // 9, k % 9
    xx, yy = ox + col * 300, ty0 + 20 + row * 16
    g.append(f'<text x="{xx}" y="{yy}" font-family="Arial" font-size="10.5" fill="#222">'
             f'{i:>2}.  {lab}:  X {x:.0f}, Y {y:.0f},  drill {d:.0f} mm</text>')
totw = ox * 2 + BL * S
toth = ty0 + 20 + 9 * 16 + 30
defs = ('<defs><marker id="a" viewBox="0 0 10 10" refX="5" refY="5" markerWidth="5" markerHeight="5" '
        'orient="auto-start-reverse"><path d="M0,2 L5,5 L0,8" fill="none" stroke="#c0392b"/></marker></defs>')
with open("out/layout_plan.svg", "w", encoding="utf-8") as fh_:
    fh_.write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{totw:.0f}" height="{toth:.0f}" '
              f'viewBox="0 0 {totw:.0f} {toth:.0f}"><rect width="100%" height="100%" fill="#fff"/>{defs}'
              + "\n".join(g) + "</svg>")

print(f"MDF {T} mm, kerf {KERF} mm, sheet {SW:g}x{SH:g} -> {len(mdf_sheets)} MDF + {len(acr_sheets)} acrylic sheets, "
      f"{len(parts)} parts, {len(DRILL)} holes to drill")
for n, s in enumerate(mdf_sheets, 1):
    print(f"  sheet_{n}: " + ", ".join(p.name for p, *_ in s["placed"]))
