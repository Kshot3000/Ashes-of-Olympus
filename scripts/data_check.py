#!/usr/bin/env python3
"""Structural check of every CSV under Data/: readable, header without
duplicates or empty names, rows matching the header width, unique Ids."""
import csv
import sys
from pathlib import Path

DATA = Path(__file__).resolve().parent.parent / "Data"


def main():
    bad = 0
    files = sorted(DATA.rglob("*.csv"))
    for path in files:
        try:
            with open(path, newline="", encoding="utf-8") as f:
                reader = csv.reader(f)
                header = next(reader)
                if not header or any(not h.strip() for h in header):
                    print(f"BAD {path.relative_to(DATA)}: missing/empty header")
                    bad += 1
                    continue
                if len(set(header)) != len(header):
                    print(f"BAD {path.relative_to(DATA)}: duplicate header names")
                    bad += 1
                    continue
                seen_ids = set()
                for lineno, row in enumerate(reader, start=2):
                    if not row:
                        continue
                    if len(row) != len(header):
                        print(f"BAD {path.relative_to(DATA)}:{lineno}: "
                              f"{len(row)} fields, header has {len(header)}")
                        bad += 1
                    if "Id" in header and len(row) == len(header):
                        ident = row[header.index("Id")]
                        if ident in seen_ids:
                            print(f"BAD {path.relative_to(DATA)}:{lineno}: duplicate Id {ident}")
                            bad += 1
                        seen_ids.add(ident)
        except Exception as exc:
            print(f"BAD {path.relative_to(DATA)}: {exc}")
            bad += 1
    if not files:
        print("BAD data_check: no CSV files found", file=sys.stderr)
        return 1
    print(f"data_check: ok ({len(files)} CSV file(s))")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
