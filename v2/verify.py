"""Run from any directory with Python 3.10+. No network or game installation required."""
from collections import Counter
import csv
from hashlib import sha256
from math import dist
from pathlib import Path
from statistics import median

ROOT = Path(__file__).resolve().parent / "data"


def read(name):
    with (ROOT / (name + ".csv")).open(encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


def check(ok, msg):
    if not ok:
        raise ValueError(msg)


def verify():
    original = read("export")
    check(sha256((ROOT / "export.csv").read_bytes()).hexdigest() ==
          "c7b56679e7248c5c212dfa723228459b17ea191f4645783ee7f428d15d11632b", "export bytes")
    samples = {round(float(q["模拟秒"]) * 6): q for q in original}
    check(len(samples) == 1200 and all(q["种子"] == "73129" and q["干预"] == "0"
                                      for q in original), "source")
    timeline = read("timeline")
    common = 0
    for row in timeline:
        a = {k: int(v) for k, v in row.items() if k != "elapsed_days"}
        t = a["tick"]
        check(200 + a["born"] == a["dead"] + a["n"], f"population at {t}")
        check(a["age"] + a["hunger"] == a["dead"], f"deaths at {t}")
        check(80 + a["sprout"] == a["trees"] + a["lost"], f"grove at {t}")
        check(a["sprout"] == a["from_pits"] + a["from_fruit"], f"sprouts at {t}")
        check(a["produced"] == a["fruit"] + a["eaten"] + a["f_mature"], f"fruit at {t}")
        if t in samples:
            common += 1
            for x, y in zip(("n", "trees", "fruit", "born", "dead", "maxgen"),
                            ("存活灵兔", "灵树数量", "地面灵果", "累计出生", "累计死亡", "最高世代")):
                check(a[x] == int(samples[t][y]), f"export {y} at {t}")
    check(common == 51 and t == 124421, "common time points")
    check(a["pits"] - a["from_pits"] - a["p_soil"] - a["p_space"] == 1, "pending seed")
    check(sum(int(q["meals"]) for q in read("fruit-age")) == a["eaten"], "fruit ages")
    jumps = read("jumps")
    check(len(jumps) == a["jumps"] == 288 and len({j["rabbit"] for j in jumps}) == 249, "jumps")
    gap = min(float(j["min_center_gap_m"]) for j in jumps if j["min_center_gap_m"])
    check(gap > 0, "rock footprint")
    family = read("final-families")
    last_birth = max(int(q["birth_tick"]) for q in family)
    late = Counter(q["rabbit"] for q in read("late-meals") if int(q["tick"]) > last_birth)
    check(late == {"4585": 28, "4577": 4, "4581": 3}, "late meals")
    check(all(int(q["with_fruit_slot"]) == 0 for q in read("last-three")
              if q["rabbit"] in ("4584", "4586")), "perception")
    partners = read("partners")
    check(min(float(q["distance_m"]) for q in partners if q["distance_m"]) == 21.5775, "distance")
    pts = read("terminal-map")
    def point(q):
        return float(q["x_m"]), float(q["y_m"])
    end_dist = min(dist(point(pts[0]), point(v)) for v in pts if v["type"] == "fruit")
    check(round(end_dist, 2) == 199.52, "final map")
    rows = read("branches")
    runs = {(int(r["run"]), int(r["trees"]), int(r["zero"])): r for r in rows}
    check(len(runs) == len(rows) == 48, "branch count")
    for q in rows:
        check(21 + int(q["births"]) == int(q["dead"]) + int(q["n"]), "branch population")
    groups = []
    for a, b in ((0, 0), (0, 1), (1, 0), (1, 1)):
        groups.append([int(runs[i, a, b]["n"]) for i in range(12)])
    check(list(map(median, groups)) == [4, 2, 34, 35], "branch medians")
    check(all(b > a for a, b in zip(groups[0], groups[2])), "tree intervention")
    print(f"PASS | {common} common samples | 288 jumps | 48 branches | medians 4, 2, 34, 35")


if __name__ == "__main__":
    verify()
