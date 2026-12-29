"""Summarise a dashboard export. Pass a CSV path as the first argument."""
import csv
import sys
from statistics import mean

with open(sys.argv[1], encoding="utf-8-sig") as f:
    rows=list(csv.DictReader(f))
if not rows:
    sys.exit("Empty capture")
watts=[float(row["W"]) for row in rows]
energy=float(rows[-1]["Wh"])-float(rows[0]["Wh"])
print("Source",rows[0]["source"],"Samples",len(rows))
print(f"Mean {mean(watts):.4f} W, peak {max(watts):.4f} W")
print(f"Energy between endpoints {energy:.7f} Wh")
