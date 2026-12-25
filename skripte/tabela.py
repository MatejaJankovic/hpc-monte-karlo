"""Ispisuje medijane merenja i ubrzanja u odnosu na sekvencijalnu skalarnu verziju."""

import csv
import statistics
import sys
from collections import defaultdict

merenja = defaultdict(list)
with open(sys.argv[1] if len(sys.argv) > 1 else "rezultati/merenja.csv", encoding="utf-8") as f:
    for r in csv.DictReader(f, delimiter=";"):
        kljuc = (r["grupa"], r["jezgro"], int(r["procesa"]), int(r["niti"]), r["raspored"])
        merenja[kljuc].append(float(r["brzina"]))

medijana = {k: statistics.median(v) for k, v in merenja.items()}
skalarna = medijana[("jezgro", "skalarno", 1, 1, "-")]

print(f"{'grupa':<9}{'jezgro':<10}{'proc':>5}{'niti':>5} {'raspored':<9}"
      f"{'Mkoraka/s':>10}{'najmanje':>10}{'najvise':>10}{'ubrzanje':>10}{'efikasnost':>12}")
for k, v in medijana.items():
    grupa, jezgro, procesa, niti, raspored = k
    # Efikasnost: ubrzanje prema istom jezgru na jednoj niti, podeljeno brojem radnika.
    efikasnost = v / medijana[("jezgro", jezgro, 1, 1, "-")] / (procesa * niti)
    print(f"{grupa:<9}{jezgro:<10}{procesa:>5}{niti:>5} {raspored:<9}{v:>10.1f}"
          f"{min(merenja[k]):>10.1f}{max(merenja[k]):>10.1f}{v / skalarna:>9.1f}x{efikasnost:>11.0%}")
