"""
Build the Arabic assembly guide (assembly_guide.html) from the real laser parts.
It runs generate.py in a temp folder (so out/ is not touched) and draws the same shapes.
Needs shapely. Print to PDF with Chrome: --headless --print-to-pdf
"""
import contextlib
import io
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ns = {"__name__": "gen", "__file__": os.path.join(HERE, "generate.py")}
src = open(ns["__file__"], encoding="utf-8").read()
old, argv = os.getcwd(), sys.argv
with tempfile.TemporaryDirectory() as tmp:
    os.chdir(tmp)
    sys.argv = ["generate.py"]
    with contextlib.redirect_stdout(io.StringIO()):
        exec(compile(src, "generate.py", "exec"), ns)
    os.chdir(old)
sys.argv = argv
geom_d, place_geom, Point = ns["geom_d"], ns["place_geom"], ns["Point"]
P = {}
for p in ns["parts"]:
    code = p.name.split()[0]
    if code in ("H9", "H10"):
        code += "-" + p.name.split()[-1]
    P[code] = p
SHEET = {}
for n, s in enumerate(ns["mdf_sheets"], 1):
    for q, *_ in s["placed"]:
        SHEET[id(q)] = n

COL = {"H": "#1f6f8b", "K": "#c2571a", "B": "#2471a3", "S": "#7d3c98", "Y": "#8a6d1b",
       "G": "#3d7a37", "R": "#8d5a3b", "C": "#b03060", "T": "#777"}


def col(code):
    return COL[code[0]]


def svg(body, x0, y0, w, h, wpx, cls=""):
    return (f'<svg class="{cls}" xmlns="http://www.w3.org/2000/svg" viewBox="{x0:.1f} {y0:.1f} {w:.1f} {h:.1f}" '
            f'style="width:{wpx:.0f}px;height:{wpx*h/w:.0f}px" direction="ltr">{body}</svg>')


def txt(x, y, s, sz, c="#222", a="middle", b=True, halo=True):
    hl = f'stroke="#fff" stroke-width="{sz*.28:.2f}" paint-order="stroke" stroke-linejoin="round"' if halo else ""
    return (f'<text x="{x:.1f}" y="{y:.1f}" font-size="{sz:.1f}" fill="{c}" text-anchor="{a}" {hl} '
            f'font-weight="{700 if b else 400}">{s}</text>')


def part_svg(code, maxw=200, maxh=120):
    p = P[code]
    g = place_geom(p.geom, p, 0, 0, False)
    k = min(maxw / p.w, maxh / p.h)
    body = f'<path d="{geom_d(g)}" fill="#e9d3ac" fill-rule="evenodd" stroke="#5a3d1e" stroke-width="{1/k:.2f}"/>'
    for e in p.engrave:
        body += f'<path d="{geom_d(place_geom(e, p, 0, 0, False))}" fill="none" stroke="#2c5fb3" stroke-width="{.8/k:.2f}"/>'
    for tx, ty, t, sz in p.texts:
        pt = place_geom(Point(tx, ty), p, 0, 0, False)
        body += (f'<text x="{pt.x:.1f}" y="{pt.y:.1f}" font-size="{sz}" fill="#2c5fb3" text-anchor="middle" '
                 f'dominant-baseline="middle">{t}</text>')
    return svg(body, -1, -1, p.w + 2, p.h + 2, p.w * k)


def size(code):
    p = P[code]
    return round(p.w - .1), round(p.h - .1)


def card(codes, name, mark, where, maxw=200, maxh=110, wide=False):
    codes = codes.split()
    w, h = size(codes[0])
    for c in codes[1:]:
        assert size(c) == (w, h) and P[c].geom.equals(P[codes[0]].geom), codes    # truly interchangeable
    lab = " = ".join(c.replace("-1", "").replace("-2", " ") for c in codes) if codes[0][:2] not in ("H9", "H1") or codes[0] == "H1" \
        else codes[0].split("-")[0]
    n = f'<b class="n">{len(codes)} قطع متطابقة</b>' if len(codes) > 2 else \
        '<b class="n">قطعتين متطابقتين</b>' if len(codes) == 2 else ""
    sh = sorted({SHEET[id(P[c])] for c in codes})
    return (f'<div class="card{" wide" if wide else ""}"><div class="pic">{part_svg(codes[0], maxw, maxh)}</div><div class="inf">'
            f'<div><span class="code" style="background:{col(codes[0])}"><bdi>{lab}</bdi></span> <b>{name}</b> {n}</div>'
            f'<div class="dim"><bdi>{w} × {h}</bdi> مم <span>· لوح الليزر رقم {" و".join(map(str, sh))}</span></div>'
            f'<div><i>تعرفها من:</i> {mark}</div><div><i>مكانها:</i> {where}</div></div></div>')


# ---------------- oblique exploded drawings ----------------
def ob(x, y, z):
    return x + .5 * y, -(z + .38 * y)


def exploded(panels, wpx, sz):
    """panels: (x0,y0,z0,x1,y1,z1,label,face) ; drawn back to front"""
    body, pts = "", []
    labs = ""
    for x0, y0, z0, x1, y1, z1, lab, face in panels:
        top = [(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
        fr = [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)]
        ri = [(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)]
        for f, c in ((top, "#f3e2c2"), (fr, "#e3c897"), (ri, "#c9a86f")):
            q = [ob(*v) for v in f]
            pts += q
            body += (f'<polygon points="{" ".join(f"{a:.1f},{b:.1f}" for a, b in q)}" fill="{c}" stroke="#5a3d1e" '
                     f'stroke-width="{sz*.06:.2f}" stroke-linejoin="round"/>')
        f = {"t": top, "f": fr, "r": ri}[face]
        q = [ob(*v) for v in f]
        labs += txt(sum(a for a, _ in q) / 4, sum(b for _, b in q) / 4 + sz * .35, lab, sz, col(lab))
    xs, ys = [a for a, _ in pts], [b for _, b in pts]
    m = sz * .6
    return svg(body + labs, min(xs) - m, min(ys) - m, max(xs) - min(xs) + 2 * m, max(ys) - min(ys) + 2 * m, wpx)


stove = exploded([(3, 39, 0, 47, 42, 27, "K3", "f"), (-16, 0, 0, -13, 42, 27, "K4", "t"), (63, 0, 0, 66, 42, 27, "K5", "r"),
                  (3, -14, 0, 47, -11, 27, "K2", "f"), (0, 0, 44, 50, 42, 47, "K1", "t")], 250, 9)
stand = exploded([(0, 0, 0, 3, 20, 16, "S2", "r"), (37, 0, 0, 40, 20, 16, "S3", "r"), (0, 0, 24, 40, 20, 27, "S1", "t")], 190, 6)
bed = exploded([(0, 157, 0, 200, 160, 60, "R2", "f"), (-30, 3, 0, -27, 157, 60, "R3", "t"), (227, 3, 0, 230, 157, 60, "R4", "r"),
                (0, -45, 0, 200, -42, 60, "R1", "f")], 290, 17)
cons = exploded([(0, 0, -55, 310, 160, -52, "C2", "f"), (0, 157, 0, 310, 160, 45, "C4", "f"), (-45, 0, 0, -42, 160, 45, "C5", "t"),
                 (352, 0, 0, 355, 160, 45, "C6", "r"), (0, -40, 0, 310, -37, 45, "C3", "f"),
                 (0, 0, 85, 310, 160, 88, "C1", "t")], 400, 22)


# ---------------- plans ----------------
def plan(x0, y0, x1, y1, wpx, detail):
    X, Y = (lambda v: v), (lambda v: 500 - v)
    o = []

    def r(a, b, c, d, f, s="#555", sw=1.0):
        o.append(f'<rect x="{X(a):.1f}" y="{Y(d):.1f}" width="{c-a:.1f}" height="{d-b:.1f}" fill="{f}" stroke="{s}" stroke-width="{sw}"/>')
    f = 13 if detail == 0 else 10
    L = lambda x, y, s, c=None, z=None: o.append(txt(X(x), Y(y) + (z or f) * .35, s, z or f, c or col(s)))
    r(0, 0, 800, 500, "#f1dfb9", "#6b4a2b", 2.5)
    HX, HY = 20, 165
    r(HX, HY, HX + 440, HY + 325, "#fffaf0", "#1f6f8b", 1)
    w = "#1f6f8b"
    for a, b, c, d in ((0, 0, 225, 3), (261, 0, 440, 3), (0, 322, 440, 325), (0, 3, 3, 322), (437, 3, 440, 322),
                       (200, 3, 203, 63), (200, 98, 203, 227), (200, 262, 203, 322), (283, 3, 286, 63),
                       (283, 98, 286, 227), (283, 262, 286, 322), (3, 175, 200, 178)):
        r(HX + a, HY + b, HX + c, HY + d, w, w, 1)
    r(225, 8, 301, 160, "#e4cd97")
    r(480, 10, 790, 170, "#f3d9e2")
    r(490, 320, 690, 480, "#d9b48f")
    r(705, 330, 790, 440, "#cfe6f5")
    r(478, 298, 700, 301, COL["G"], COL["G"])
    r(474, 305, 477, 490, COL["G"], COL["G"])
    for px in (238, 288):
        for py in (45, 120):
            r(px - 1.5, py - 12, px + 1.5, py + 12, COL["G"], COL["G"])
    if detail != 2:
        r(40, 295, 90, 337, "#f5cdb0")
        r(130, 265, 170, 285, "#e3cfee")
        r(110, 465, 150, 485, "#e3cfee")
        r(23, 390, 52, 440, "#c9dff0")
    T = lambda x, y, s, z=12: o.append(txt(x, Y(y), s, z, "#333", b=False))
    if detail == 0:
        T(120, 222, "المطبخ"), T(120, 365, "الحمام"), T(264, 318, "الطرقة"), T(382, 318, "الصالة")
        T(263, 78, "الممشى", 11), L(263, 95, "Y1")
        T(635, 70, "الكونسول", 15), L(635, 100, "C1..C6", COL["C"], 15)
        T(590, 385, "حوض الزرع", 13), L(590, 410, "R1..R4", COL["R"])
        T(747, 375, "الخزان", 12), L(747, 400, "G12")
        L(65, 316, "K", COL["K"]), L(150, 275, "S", COL["S"]), L(130, 475, "S", COL["S"]), L(38, 415, "B", COL["B"], 11)
        L(590, 286, "G7"), L(463, 400, "G8", None, 11)
        L(238 - 22, 45, "G"), L(238 - 22, 120, "G"), L(288 + 24, 45, "G"), L(288 + 24, 120, "G")
        L(120, 165, "H1"), L(120, 489, "H2"), L(23, 350, "H3", None, 11), L(449, 250, "H4", None, 11)
        L(221, 290, "H5", None, 11), L(304, 290, "H6", None, 11), L(170, 342, "H7")
    if detail == 1:
        L(120, 166, "H1"), L(240, 488, "H2"), L(23, 360, "H3"), L(457, 328, "H4")
        L(221, 328, "H5"), L(304, 328, "H6"), L(120, 342, "H7")
        L(65, 316, "K1..K5", COL["K"], 8), L(150, 275, "S+G5", COL["S"], 8), L(130, 475, "S+G6", COL["S"], 8), L(38, 415, "B1..4", COL["B"], 8)
        T(90, 235, "المطبخ", 11), T(130, 405, "الحمام", 11), T(263, 250, "الطرقة", 11), T(382, 250, "الصالة", 11)
        o.append(txt(263, Y(176), "الباب", 9, "#a33"))
    return svg("".join(o), x0, 500 - y1, x1 - x0, y1 - y0, wpx)


full = plan(-4, -4, 804, 504, 700, 0)
house = plan(10, 150, 470, 496, 520, 1)


def sheet_svg(n, wpx):
    b = '<rect width="600" height="400" fill="#fff" stroke="#888"/>'
    labs = ""
    for p, x, y, rot in ns["mdf_sheets"][n - 1]["placed"]:
        g = place_geom(p.geom, p, x, y, rot)
        code = p.name.split()[0]
        b += f'<path d="{geom_d(g)}" fill="#f0e0c0" fill-rule="evenodd" stroke="#5a3d1e" stroke-width=".7"/>'
        c = g.centroid if g.contains(g.centroid.buffer(4)) else g.representative_point()
        labs += txt(c.x, c.y + 4, code, 13 if min(p.w, p.h) > 18 else 10, col(code))
    return svg(b + labs, -1, -1, 602, 402, wpx)


# ---------------- lookup table by size ----------------
def lookup():
    d = {}
    for c, p in P.items():
        if c == "A1":
            continue
        w, h = size(c)
        d.setdefault((max(w, h), min(w, h)), []).append(c)
    rows = []
    for (a, b), cs in sorted(d.items(), reverse=True):
        cs = list(dict.fromkeys(c.split("-")[0] for c in cs))
        rows.append(f'<tr><td><bdi>{a} × {b}</bdi></td><td>' + " ".join(
            f'<span class="code sm" style="background:{col(c)}">{c}</span>' for c in cs) + "</td></tr>")
    k = (len(rows) + 2) // 3
    return "".join("<table><tr><th>المقاس</th><th>الكود</th></tr>" + "".join(rows[i:i + k]) + "</table>" for i in range(0, len(rows), k))


def page(title, *body, n=""):
    return f'<section><h2>{f"<span class=num>{n}</span>" if n else ""}{title}</h2>{"".join(body)}</section>'


def note(s):
    return f'<div class="note">{s}</div>'


pages = [
    page("دليل تركيب الماكيت: كل قطعة مكانها فين",
         '<p>دي القاعدة الخشب من فوق. <b>إنت واقف ناحية تحت</b>، يعني الباب والكونسول ناحيتك. كل حرف مجموعة:</p>',
         f'<div class="c">{full}</div>',
         '<div class="leg">' + "".join(f'<span><b class="code sm" style="background:{COL[k]}">{k}</b> {v}</span>' for k, v in (
             ("H", "البيت"), ("K", "البوتاجاز"), ("B", "حوض الحمام"), ("S", "حامل السيرفو"), ("Y", "الممشى"),
             ("G", "أعمدة وسور ومحابس"), ("R", "حوض الزرع"), ("C", "الكونسول"))) + "</div>",
         note("<b>الأكواد مش محفورة على الخشب.</b> اعرف القطعة من المقاس والشكل، واكتب كودها عليها بالقلم الرصاص الأول."
              "<br><b>ركّب كل حاجة من غير غرا الأول.</b> لما تتأكد إنها راكبة، الزق."
              "<br><b>السقف وسطح الكونسول مايتلزقوش</b>، عشان توصل للأسلاك.")),
    page("قيس القطعة واعرف كودها",
         '<p>قيس <b>أطول ضلع × العرض</b> بالمسطرة (بالملي، ومعاهم اللسان البارز)، ودوّر هنا. فرق ملي واحد عادي.</p>',
         f'<div class="tabs">{lookup()}</div>',
         note("<b>قطع زيادة ملهاش مكان (بواقي القص):</b>"
              "<br>• مستطيلات الشبابيك: <bdi>100×40</bdi> و <bdi>90×40</bdi> و <bdi>80×40</bdi> و <bdi>70×40</bdi>"
              "<br>• مستطيلات الأبواب: <bdi>36×80</bdi> و <bdi>35×80</bdi>"
              "<br>• شباك الكونسول <bdi>280×75</bdi> وفتحة الشاشة <bdi>72×25</bdi>، وأي دواير صغيرة"
              "<br>• <b>T1</b> و <b>T2</b> (<bdi>60×30</bdi>): قطع تجربة للمحل")),
    page("أرضية البيت وحيطانه اللي بره",
         card("H0", "أرضية البيت", "أكبر قطعة فيها شقوق، ومحفور عليها KITCHEN وBATH وLIVING",
              "على القاعدة: 20 مم من الحرف الشمال، و165 مم من الحرف القدامي. كلمة FRONT ناحيتك", 300, 190, True),
         card("H1", "الحيطة القدامية", "<b>فيها الباب</b> وشباكين", "ناحيتك. كلمة KITCHEN END بره وعلى الشمال", 300, 100, True),
         card("H2", "الحيطة الورانية", "<b>من غير باب</b>، وفيها خرمين صغيرين جنب بعض", "ورا. كلمة BATH END بره، ناحية الحمام", 300, 100, True),
         card("H3", "الحيطة الشمال", "<b>شباكين</b>", "شمال، جنب المطبخ والحمام", 240, 95),
         card("H4", "الحيطة اليمين", "<b>شباك واحد</b> في النص", "يمين، جنب الصالة", 240, 95),
         note("كل حيطة ليها <b>لسان من تحت</b> بيدخل في شق في الأرضية. لو H1 أو H2 مش داخلة، لفّها الناحية التانية."), n=1),
    page("الحيطان اللي جوه",
         f'<div class="c">{house}</div>',
         card("H5 H6", "حيطتين الطرقة", "بابين، وخرم LED في النص من فوق", "على جنبين الطرقة. أي واحدة تنفع في أي ناحية", 240, 95),
         card("H7", "بين المطبخ والحمام", "<b>سادة</b>: لا باب ولا شباك", "بين الحيطة الشمال وحيطة الطرقة", 200, 95),
         note("حيطان جوه <b>أقصر 3 مم</b> من اللي بره. ده مقصود، عشان شرايح السقف تقعد فوقها."), n=2),
    page("السقف",
         card("H8", "السقف", "أكبر قطعة خالص، سادة", "فوق البيت، وطالع 5 مم من كل ناحية", 240, 160, True),
         card("H9-1 H9-2", "شريحتين طوال", "شريط رفيع طويل", "تحت السقف، ناحية قدام وناحية ورا", 260, 60, True),
         card("H10-1 H10-2", "شريحتين قصيرين", "شريط رفيع أقصر", "تحت السقف، يمين وشمال، بين الشريحتين الطوال", 190, 60, True),
         note("الزق الشرايح <b>على بطنها</b> في وش السقف اللي تحت: إطار على بُعد <b>حوالي 8.2 مم</b> من كل حرف. "
              "كده السقف بيقعد جوه الحيطان ومايتزحلقش. السقف نفسه <b>مايتلزقش</b> على البيت."), n=3),
    page("البوتاجاز (المطبخ)",
         f'<div class="c">{stove}</div>',
         card("K1", "السطح", "محفور عليه 4 عيون", "فوق", 130, 80), card("K2", "الوش", "محفور عليه الفرن والمفاتيح", "قدام، بين الجنبين", 120, 70),
         card("K3", "الضهر", "سادة، عرضها 44", "ورا، بين الجنبين", 120, 70), card("K4 K5", "الجنبين", "سادة، عرضهم <b>42</b>", "يمين وشمال", 115, 70),
         note("<b>خلي بالك:</b> K3 عرضها 44 وK4 وK5 عرضهم 42، والفرق 2 مم بس. قيسهم."
              "<br>البوتاجاز بيتحط في المطبخ لازق في الحيطة <b>H7</b>، ووشه ناحيتك."), n=4),
    page("حوض الحمام وحاملين السيرفو",
         card("B1", "سطح الحوض", "خرم كبير وخرم صغير", "بيطلع من اللوح الضهر، على ارتفاع 42 مم من الأرض. الخرم الصغير ناحية الحيطة", 120, 75),
         card("B2", "ضهر الحوض", "سادة", "لازق على الحيطة الشمال H3 جوه الحمام، وحرفه اللي تحت على ارتفاع 12 مم", 110, 80),
         card("B3 B4", "كتفين الحوض", "مثلثين", "تحت السطح، ماسكينه في الضهر", 70, 65),
         f'<div class="c">{stand}</div>',
         card("S1 S4", "سطح الحامل", "فتحة مستطيلة وخرمين مسمار", "واحد للغاز وواحد للمية", 130, 70),
         card("S2 S3 S5 S6", "رجول الحامل", "مستطيل صغير سادة", "رجلين لكل حامل، ارتفاعهم 16", 80, 60),
         card("G5 G6", "دراع المحبس", "أطرافه مدورة وفيه خرم مسمار", "فوق ترس السيرفو: واحد للغاز وواحد للمية", 130, 50),
         note("حامل الغاز فوق <b>خرم 2</b> في المطبخ. حامل المية فوق <b>خرم 4</b> في الحمام، جنب الحيطة الورانية."), n=5),
    page("الممشى والأعمدة",
         card("Y1", "لوح الممشى", "محفور عليه حجارة وكلمة DOOR، وفيه 4 شقوق", "قدام الباب. كلمة DOOR ناحية البيت، و225 مم من الحرف الشمال للقاعدة", 130, 200, True),
         card("G1 G2 G3 G4", "أعمدة الإنارة", "عمود ليه راس عريضة وخرم LED", "اللسان اللي تحت في شق من شقوق الممشى", 90, 150, True),
         note("كل عمود جنبه خرم صغير في الممشى، وده لسلك اللمبة. وش الـ LED ناحية نص الممشى."), n=6),
    page("الكونسول",
         f'<div class="c">{cons}</div>',
         card("C1", "السطح", "فتحة كبيرة، وفتحة الشاشة، ومحفور SMART HOME CONTROLLER", "فوق. خروم اللمبات والزراير ناحيتك", 250, 135, True),
         card("C2", "الأرضية", "خروم صغيرة كتير وخرم كبير", "تحت، الكتابة لفوق، وكلمة FRONT ناحيتك", 250, 135, True),
         card("C3 C4", "القدام والورا", "طوال وسادة", "أي واحدة تنفع قدام أو ورا", 240, 60),
         card("C5", "الجنب الشمال", "سادة", "شمال", 170, 60),
         card("C6", "الجنب اليمين", "خرم الفيشة وفتحة ISP", "يمين، والكتابة بره، وكلمة FRONT ناحيتك", 170, 60),
         note("مكان الكونسول: الركن القدامي اليمين، و10 مم من الحرف القدامي ومن الحرف اليمين. الخرم الكبير فوق خرم القاعدة رقم 16."
              "<br><b>C1 مايتلزقش</b> غير لما الشاشة واللمبات والزراير يتركبوا ويتجربوا."), n=7),
    page("الجنينة",
         f'<div class="c">{bed}</div>',
         card("R1 R2", "قدام وورا الحوض", "سادة، طولهم 200", "قدام وورا", 180, 65), card("R3 R4", "جناب الحوض", "سادة، طولهم <b>154</b>", "بين القدام والورا", 150, 65),
         card("G7", "السور القدامي", "سور <b>طويل</b>: 222", "قدام حوض الزرع", 230, 50), card("G8", "السور الجنب", "سور <b>قصير</b>: 185", "بين البيت وحوض الزرع", 200, 50),
         card("G9 G10 G11", "أوتاد الخرطوم", "سن من تحت وفتحة من فوق", "في التربة، والخرطوم يعدي في الفتحة", 60, 80),
         card("G12", "غطا الخزان", "محفور WATER TANK", "فوق علبة المية", 90, 85),
         note("مكان الحوض: 490 مم من الشمال و320 مم من قدام. <b>التربة تتحط في علبة بلاستيك</b> جوه الإطار، لأن الـ MDF بينفش من المية."), n=8),
    page("لو القطع لسه في ألواح الليزر",
         '<p>دي الخمس ألواح زي ما اتبعتت للمحل، وكل قطعة عليها كودها.</p>',
         '<div class="sheets">' + "".join(f'<div><b>لوح {i}</b>{sheet_svg(i, 345)}</div>' for i in range(1, 6)) + "</div>"),
]

css = """
@page{size:A4;margin:9mm}*{box-sizing:border-box}body{font:14px/1.5 'Segoe UI',Tahoma,Arial,sans-serif;color:#222;margin:0 auto;max-width:726px;background:#fff}
section{break-after:page}section:last-child{break-after:auto}h2{font-size:21px;margin:0 0 8px;border-bottom:3px solid #6b4a2b;padding-bottom:5px}
.num{display:inline-block;background:#6b4a2b;color:#fff;border-radius:50%;width:32px;height:32px;line-height:31px;text-align:center;margin-left:9px}
p{margin:5px 0 8px}.c{text-align:center;margin:4px 0 8px}svg{max-width:100%;font-family:'Segoe UI',Arial,sans-serif}
.card{display:inline-flex;vertical-align:top;flex-direction:column;width:calc(50% - 6px);margin:0 0 8px 6px;border:1px solid #d5c5a5;border-radius:8px;padding:7px 9px;break-inside:avoid}
.card.wide{width:calc(100% - 6px);flex-direction:row;gap:14px;align-items:center}.card.wide .pic{flex:0 0 310px;margin:0}.pic{text-align:center;margin-bottom:5px}
.code{color:#fff;border-radius:5px;padding:1px 8px;font-weight:700;font-size:15px;direction:ltr;unicode-bidi:isolate}.sm{font-size:13px;padding:1px 6px}.n{color:#b03030;font-size:12.5px}
.dim{font-weight:700;font-size:15px}.dim span{font-weight:400;color:#666;font-size:12.5px}i{font-style:normal;color:#7a5a33;font-weight:600}
.note{background:#fff4d6;border-right:5px solid #e0a020;border-radius:6px;padding:8px 12px;margin:6px 0;break-inside:avoid}
.leg{display:flex;flex-wrap:wrap;gap:6px 16px;margin:8px 0}.tabs{display:flex;gap:10px;align-items:flex-start}table{flex:1;border-collapse:collapse}td,th{border:1px solid #d5c5a5;padding:4px 7px;text-align:right}th{background:#f1dfb9}
.sheets{display:flex;flex-wrap:wrap;gap:10px}.sheets div{width:calc(50% - 5px)}.sheets svg{display:block}"""
html = (f'<!doctype html><html lang="ar" dir="rtl"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width">'
        f'<title>دليل تركيب الماكيت</title><style>{css}</style></head><body>{"".join(pages)}</body></html>')
open(os.path.join(HERE, "assembly_guide.html"), "w", encoding="utf-8").write(html)

# every MDF part must appear in the guide
used = set()
import re
for m in re.finditer(r'card\("([^"]+)"', open(__file__, encoding="utf-8").read()):
    used |= set(m.group(1).split())
missing = set(P) - used - {"A1", "T1", "T2"}
print("parts:", len(P), "missing from guide:", sorted(missing) or "none")
