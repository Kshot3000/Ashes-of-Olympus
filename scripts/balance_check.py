"""Checks enemy toughness, armour sets, tempers and gear text.

Mirrors the formulas in docs/02_GAME_DESIGN.md and docs/08_GEAR.md. Run: python scripts/balance_check.py
Exits with 1 if anything is outside its intended range.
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


def rows(name):
    with open(DATA / name, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def report(ok, text):
    print(f"{'ok ' if ok else 'BAD'} {text}")
    return 0 if ok else 1


def tempered(weapon, temper, upgrade, strength, skill, devotion, cunning=10):
    base = float(weapon["Base"]) * float(temper["BaseMult"])
    total = 0.0
    for key, stat in (("Str", strength), ("Skill", skill), ("Dev", devotion), ("Cun", cunning)):
        coef = float(weapon[key + "Scale"]) * float(temper[key + "Mult"]) + float(temper[key + "Add"])
        total += coef * scaling(stat)
    return base * (1 + 0.08 * upgrade) + base * total


def check_armor():
    """Each set, worn with a sword and Bronze Aspis, lands in its intended class."""
    bad = 0
    hand_weight = 4.0 + 6.0
    # Set type: (allowed protection, endurance at which the class is judged, max load share)
    want = {"Light": ((0.05, 0.11), 10, 0.70), "Medium": ((0.15, 0.21), 10, 0.70),
            "Heavy": ((0.25, 0.32), 20, 0.70)}
    sets = {}
    for r in rows("armor.csv"):
        sets.setdefault((r["Set"], r["Type"]), []).append(r)
    for (name, kind), pieces in sets.items():
        taken = math.prod(1 - float(p["Protection"]) for p in pieces)
        weight = sum(float(p["Weight"]) for p in pieces) + hand_weight
        poise = sum(int(p["Poise"]) for p in pieces)
        (low, high), endurance, limit = want[kind]
        share = weight / (45 + 1.5 * (endurance - 10))
        ok = len(pieces) == 4 and low <= 1 - taken <= high and share <= limit
        hits = math.ceil(400 / (85 * taken))
        bad += report(ok, f"{name:<18} protects {1 - taken:.0%}, poise {poise}, "
                          f"load {share:.0%} at Endurance {endurance}, dies in {hits} ordinary hits")
    return bad


def check_tempers(sword):
    """Each temper is the best choice for the build it is meant for."""
    bad = 0
    builds = {"T_Heavy": (40, 10, 10), "T_Keen": (10, 40, 10), "T_Devout": (10, 10, 40)}
    tempers = {r["Id"]: r for r in rows("tempers.csv")}
    for want, stats in builds.items():
        scores = {i: tempered(sword, t, 3, *stats) for i, t in tempers.items()}
        best = max(scores, key=scores.get)
        bad += report(best == want, f"{want:<18} best for its build ({scores[want]:.0f} attack, "
                                    f"Plain {scores['T_Plain']:.0f})")
    return bad


def check_text():
    """Every piece of gear has a description."""
    known = {r["Id"] for r in rows("text/items_act1.csv")}
    missing = [r["Id"] for f in ("armor.csv", "shields.csv", "votives.csv", "forms.csv", "weapons.csv")
               for r in rows(f) if r["Id"] not in known]
    return report(not missing, f"gear descriptions, missing: {missing or 'none'}")


def check_callings():
    """Level matches stats, no stat under 8, starting gear exists and allows a medium dodge."""
    bad = 0
    stats = ("Vitality", "Endurance", "Strength", "Skill", "Devotion", "Cunning")
    weight = {r["Id"]: float(r["Weight"]) for f in ("weapons.csv", "shields.csv") for r in rows(f)}
    for c in rows("callings.csv"):
        values = [int(c[s]) for s in stats]
        carried = 6.0 + weight.get(c["Weapon"], 999) + (weight.get(c["LeftHand"], 999) if c["LeftHand"] else 0)
        share = carried / (45 + 1.5 * (int(c["Endurance"]) - 10))
        ok = sum(values) - 50 == int(c["Level"]) and min(values) >= 8 and share <= 0.70
        bad += report(ok, f"{c['Name']:<18} level {sum(values) - 50}, load {share:.0%}")
    return bad


def main():
    sword = next(r for r in rows("weapons.csv") if r["Id"] == "W_ShoreSword")
    bad = check_armor() + check_tempers(sword) + check_callings() + check_text()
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
