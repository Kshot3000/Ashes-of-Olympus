"""Checks that enemies die in the intended number of light attacks.

Mirrors the formulas in docs/02_GAME_DESIGN.md. Run: python scripts/balance_check.py
Exits with 1 if any enemy is outside its MinHits..MaxHits range.
"""
import csv
import math
import sys
from pathlib import Path

DATA = Path(__file__).resolve().parent.parent / "Data"
CURVE = [(10, 0.0), (40, 0.60), (60, 0.85), (99, 1.0)]


def scaling(stat):
    if stat <= CURVE[0][0]:
        return 0.0
    for (x0, y0), (x1, y1) in zip(CURVE, CURVE[1:]):
        if stat <= x1:
            return y0 + (y1 - y0) * (stat - x0) / (x1 - x0)
    return 1.0


def attack(weapon, level, upgrade):
    # Assumes 40% of gained levels go into the weapon's better damage stat.
    stat = 10 + 0.4 * (level - 10)
    base = float(weapon["Base"])
    coef = max(float(weapon["StrScale"]), float(weapon["SkillScale"]))
    return base * (1 + 0.08 * upgrade) + base * coef * scaling(stat)


def damage(a, defence, move=1.0):
    return max(1.0, a * move * a / (a + defence))


def main():
    with open(DATA / "weapons.csv", newline="", encoding="utf-8") as f:
        weapons = {r["Id"]: r for r in csv.DictReader(f)}
    sword = weapons["W_ShoreSword"]
    bad = 0
    with open(DATA / "enemies.csv", newline="", encoding="utf-8") as f:
        for e in csv.DictReader(f):
            a = attack(sword, int(e["ExpectedLevel"]), int(e["ExpectedUpgrade"]))
            hits = math.ceil(float(e["HP"]) / damage(a, float(e["Defence"])))
            ok = int(e["MinHits"]) <= hits <= int(e["MaxHits"])
            bad += not ok
            print(f"{'ok ' if ok else 'BAD'} {e['Id']:<18} {hits:>3} hits "
                  f"(target {e['MinHits']}-{e['MaxHits']})")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
