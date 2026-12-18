"""Printable drilling plan for the carpenter (PDF A3 landscape + PNG), built from generate.py's layout."""
import io
import runpy
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, Circle

sys.argv = [sys.argv[0]]
_out = sys.stdout
sys.stdout = io.StringIO()
ns = runpy.run_path("generate.py")
sys.stdout = _out

BL, BW = ns["BL"], ns["BW"]
HX, HY, HL, HW = ns["HX"], ns["HY"], ns["HL"], ns["HW"]
CX, CY, CL, CD = ns["CX"], ns["CY"], ns["CL"], ns["CD"]
YX, YY, YL, YD = ns["YX"], ns["YY"], ns["YL"], ns["YD"]
BEDX, BEDY, BEDL, BEDD = ns["BEDX"], ns["BEDY"], ns["BEDL"], ns["BEDD"]
TANKX, TANKY = ns["TANKX"], ns["TANKY"]
DRILL = ns["DRILL"]

fig = plt.figure(figsize=(16.54, 11.69))            # A3 landscape
ax = fig.add_axes([0.04, 0.30, 0.92, 0.62])
ax.set_xlim(-50, BL + 40)
ax.set_ylim(-45, BW + 30)
ax.set_aspect("equal")
ax.axis("off")


def rect(x0, y0, w, h, **kw):
    ax.add_patch(Rectangle((x0, y0), w, h, **kw))


# board + 50 mm grid
rect(0, 0, BL, BW, facecolor="#f3e3c3", edgecolor="#5d4037", linewidth=2.2)
for x in range(50, int(BL), 50):
    ax.plot([x, x], [0, BW], color="#d9c49c", linewidth=0.5, zorder=0.5)
for y in range(50, int(BW), 50):
    ax.plot([0, BL], [y, y], color="#d9c49c", linewidth=0.5, zorder=0.5)
for x in range(0, int(BL) + 1, 100):
    ax.text(x, -12, f"{x}", ha="center", va="top", fontsize=8, color="#7a5a3a")
for y in range(0, int(BW) + 1, 100):
    ax.text(-8, y, f"{y}", ha="right", va="center", fontsize=8, color="#7a5a3a")
ax.text(BL / 2, -30, "X (mm) from the LEFT edge", ha="center", fontsize=10, color="#5d4037")
ax.text(-40, BW / 2, "Y (mm) from the FRONT edge", rotation=90, va="center", fontsize=10, color="#5d4037")
ax.text(BL / 2, BW + 12, "BACK", ha="center", fontsize=10, color="#5d4037")
ax.text(BL / 2, 4, "FRONT", ha="center", fontsize=9, color="#5d4037", va="bottom")

# feet (under the board)
for fx, fy in ((30, 30), (730, 30), (30, 430), (730, 430)):
    rect(fx, fy, 40, 40, facecolor="none", edgecolor="#8d6e63", linestyle="--", linewidth=1.2)
    ax.text(fx + 20, fy + 20, "foot\n(under)", ha="center", va="center", fontsize=6.5, color="#8d6e63")

# laser parts placement (for reference)
rect(HX, HY, HL, HW, facecolor="white", edgecolor="#222", linewidth=1.6)
ax.text(HX + HL / 2, HY + 40, "HOUSE (laser floor plate H0)  440 x 325", ha="center", fontsize=9, weight="bold")
rect(YX, YY, YL, YD, facecolor="#e8d3ad", edgecolor="#7a5a3a", linewidth=1)
ax.text(YX + YL / 2, YY + YD / 2, "path\nplate\nY1", ha="center", va="center", fontsize=7)
rect(CX, CY, CL, CD, facecolor="#eee2cf", edgecolor="#555", linewidth=1.4)
ax.text(CX + CL / 2, CY + CD - 18, "CONSOLE  310 x 160", ha="center", fontsize=9, weight="bold")
rect(BEDX, BEDY, BEDL, BEDD, facecolor="#d7b98e", edgecolor="#5d4037", linewidth=1.2)
ax.text(BEDX + BEDL / 2, BEDY + BEDD / 2, "RAISED BED\n200 x 160", ha="center", va="center", fontsize=8)
rect(TANKX, TANKY, 85, 110, facecolor="#cfe6f6", edgecolor="#2471a3", linewidth=1.2)
ax.text(TANKX + 42, TANKY + 55, "TANK", ha="center", va="center", fontsize=8, color="#1b4f72")

# holes
for i, (lab, x, y, d) in enumerate(DRILL, 1):
    ax.add_patch(Circle((x, y), max(d / 2, 4), facecolor="#e53935", edgecolor="#7b1f1c", linewidth=1, zorder=5))
    ax.text(x + 7, y + 6, str(i), fontsize=10, weight="bold", color="#7b1f1c", zorder=6)

fig.text(0.04, 0.955, "SMART HOME MODEL - DRILLING PLAN FOR THE WOODEN BOARD (800 x 500 mm, top view)",
         fontsize=16, weight="bold")
fig.text(0.04, 0.932, "Red circles = holes to drill through the board. Dashed squares = 4 feet (40 x 40, ~30 mm high) under the board. "
         "Grid = 50 mm.", fontsize=10, color="#444")

# table
tab = fig.add_axes([0.04, 0.02, 0.92, 0.25])
tab.axis("off")
rows = [[str(i), lab, f"{x:.0f}", f"{y:.0f}", f"{d:.0f} mm"] for i, (lab, x, y, d) in enumerate(DRILL, 1)]
half = (len(rows) + 1) // 2
for k, chunk in enumerate((rows[:half], rows[half:])):
    t = tab.table(cellText=chunk, colLabels=["#", "Hole for", "X (mm)", "Y (mm)", "Drill bit"],
                  colWidths=[0.04, 0.24, 0.07, 0.07, 0.08], cellLoc="left",
                  bbox=[k * 0.5, 0.0, 0.48, 1.0])
    t.auto_set_font_size(False)
    t.set_fontsize(9.5)
    for (r_, c_), cell in t.get_celld().items():
        cell.set_edgecolor("#bbb")
        if r_ == 0:
            cell.set_facecolor("#5d4037")
            cell.get_text().set_color("white")
            cell.get_text().set_weight("bold")

fig.savefig("drill_plan.pdf")
fig.savefig("drill_plan.png", dpi=110)
print("ok", len(DRILL))
