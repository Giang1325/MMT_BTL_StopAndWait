"""Doc results/ket_qua.csv va ve do thi U theo p -> results/do_thi_U.png"""
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")                      # Chi luu file anh, khong mo cua so
import matplotlib.pyplot as plt

folder = Path(__file__).resolve().parent / "results"

with open(folder / "ket_qua.csv", newline="") as f:
    rows = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]

rows_log = [r for r in rows if r["p"] > 0]  # Truc log khong ve duoc p = 0
p = [r["p"] for r in rows_log]

fig, ax = plt.subplots(figsize=(8, 4.8), dpi=150)
ax.plot(p, [r["U_ly_thuyet"] for r in rows_log],
        color="#257de0", linewidth=2, label="Lý thuyết")
ax.plot(p, [r["U_mo_phong"] for r in rows_log], "o",
        color="#f47230", markersize=8, markeredgecolor="white", label="Mô phỏng")

for r in rows_log:
    ax.annotate(f'{r["U_mo_phong"]:.1f}%', (r["p"], r["U_mo_phong"]),
                textcoords="offset points", xytext=(4, 8), ha="left", fontsize=9)

ax.set_xscale("log")
ax.set_xlim(7e-5, 0.4)
ax.set_ylim(0, 100)
ax.set_xlabel("Xác suất mất gói p (thang log)")
ax.set_ylabel("Hiệu suất U (%)")
ax.set_title("Hiệu suất stop-and-wait theo xác suất mất gói")
ax.grid(True, color="#e5e5e5", linewidth=0.8)
ax.set_axisbelow(True)
ax.spines[["top", "right"]].set_visible(False)
ax.legend(frameon=False, loc="lower left")

fig.tight_layout()
fig.savefig(folder / "do_thi_U.png")
print("Da ve: results/do_thi_U.png")
