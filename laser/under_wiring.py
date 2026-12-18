"""Draws under_wiring.png: where the shared + and - wires run UNDER the board (board flipped, FRONT at the top)."""
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, Circle

fig, ax = plt.subplots(figsize=(13, 9))
ax.add_patch(Rectangle((0, 0), 800, 500, fc="#f3e3c3", ec="#5d4037", lw=3))
ax.add_patch(Rectangle((20, 165), 440, 325, fc="white", ec="#999", ls="--", lw=1.5, alpha=.7))
ax.add_patch(Rectangle((480, 10), 310, 160, fc="#eadfd0", ec="#999", ls="--", lw=1.5))
for x, y in ((50, 50), (750, 50), (50, 450), (750, 450)):
    ax.add_patch(Rectangle((x-20, y-20), 40, 40, fc="#cbb994", ec="#777"))
    ax.text(x, y, "foot", ha="center", va="center", fontsize=8)
ax.text(330, 190, "HOUSE (other side)", color="#888", fontsize=11, ha="center")
ax.text(690, 60, "CONSOLE (other side)", color="#888", fontsize=10, ha="center", va="bottom")

R, K = "#e02020", "#111111"
ax.plot([629, 629, 180, 180], [120, 250, 250, 462], color=R, lw=5, solid_joinstyle="round")
ax.plot([645, 645, 200, 200], [120, 270, 270, 474], color=K, lw=5, solid_joinstyle="round")
# name, hole, label offset, red tap, black tap
parts = [
    ("1  GAS SENSOR", (70, 225), (0, -22), [(180, 252), (110, 252), (74, 232)], [(200, 300), (70, 300), (70, 236)]),
    ("2  GAS SERVO", (150, 275), (-48, 4), [(180, 270), (157, 270)], [(200, 284), (156, 284)]),
    ("3  WATER SENSOR\n(black only)", (125, 405), (-62, 0), None, [(200, 405), (134, 405)]),
    ("4  WATER SERVO", (130, 475), (-30, 19), [(180, 462), (138, 468)], [(200, 474), (170, 480), (139, 480)]),
    ("5  MOTION SENSOR", (263, 477), (70, 4), [(180, 440), (240, 440), (258, 470)], [(200, 455), (235, 455), (255, 480)]),
]
for name, (x, y), (dx, dy), red, blk in parts:
    for path, c in ((red, R), (blk, K)):
        if path:
            ax.plot(*zip(*path), color=c, lw=2.2)
            ax.add_patch(Circle(path[0], 5.5, fc="#ffd54f", ec=c, lw=2, zorder=5))
    ax.add_patch(Circle((x, y), 9, fc="#1e88e5", ec="white", lw=1.5, zorder=6))
    ax.text(x+dx, y+dy, name, fontsize=11, weight="bold", ha="center", va="center", zorder=7,
            bbox=dict(fc="white", ec="none", alpha=.85, pad=1.5))
ax.add_patch(Circle((635, 120), 17, fc="#1e88e5", ec="white", lw=2, zorder=3))
ax.text(635, 88, "BIG HOLE → breadboard\nRED to (+)   BLACK to (−)", ha="center", va="center", fontsize=11, weight="bold")
ax.text(420, 238, "RED  +", color=R, fontsize=13, weight="bold", ha="center", va="center")
ax.text(420, 284, "BLACK  −", color=K, fontsize=13, weight="bold", ha="center", va="center")
ax.text(400, -14, "FRONT (door side)", ha="center", va="center", fontsize=14, weight="bold")
ax.text(400, 514, "BACK", ha="center", va="center", fontsize=14, weight="bold")
ax.add_patch(Circle((500, 395), 5.5, fc="#ffd54f", ec=K, lw=2)); ax.text(512, 395, "solder point (bare spot on the long wire)", va="center", fontsize=11)
ax.add_patch(Circle((500, 425), 9, fc="#1e88e5", ec="white")); ax.text(514, 425, "hole in the board", va="center", fontsize=11)
ax.set_title("UNDER THE BOARD  (board flipped: FRONT edge is at the top)", fontsize=15, weight="bold")
ax.set_xlim(-10, 810); ax.set_ylim(525, -28)      # Y inverted = seen from below
ax.set_aspect("equal"); ax.axis("off")
fig.tight_layout(); fig.savefig("under_wiring.png", dpi=110)
