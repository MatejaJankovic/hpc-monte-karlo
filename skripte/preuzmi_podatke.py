"""Preuzima kripto tržišta sa Polymarket-a i cene sa Binance-a i pravi podaci/trzista.csv.

Koristi samo standardnu biblioteku i javne API-je (bez naloga i ključeva).
Pokretanje: python3 skripte/preuzmi_podatke.py [izlazna_datoteka]
"""

import json
import math
import re
import statistics
import sys
import time
import urllib.parse
import urllib.request
from datetime import datetime, timezone

POLYMARKET = "https://gamma-api.polymarket.com/public-search"
BINANCE = "https://data-api.binance.vision/api/v3/klines"
VALUTE = {"Bitcoin": "BTCUSDT", "Ethereum": "ETHUSDT"}
DANA_ISTORIJE = 60
SATI_GODISNJE = 365.25 * 24
NAJVISE_DANA = 8


def preuzmi(adresa, **parametri):
    zahtev = urllib.request.Request(
        f"{adresa}?{urllib.parse.urlencode(parametri)}", headers={"User-Agent": "Mozilla/5.0"}
    )
    with urllib.request.urlopen(zahtev, timeout=30) as odgovor:
        return json.load(odgovor)


def cene_po_satu(simbol):
    """Cene zatvaranja jednočasovnih sveća za poslednjih DANA_ISTORIJE dana."""
    od = int((time.time() - DANA_ISTORIJE * 86400) * 1000)
    cene = []
    while True:
        svece = preuzmi(BINANCE, symbol=simbol, interval="1h", startTime=od, limit=1000)
        cene += [float(s[4]) for s in svece]
        if len(svece) < 1000:
            return cene
        od = svece[-1][0] + 1


def proceni(cene):
    """Razdvaja obične promene od skokova: skok je promena veća od 4 st. devijacije."""
    promene = [math.log(b / a) for a, b in zip(cene, cene[1:])]
    obicne = promene
    while True:
        granica = 4 * statistics.pstdev(obicne)
        nove = [r for r in promene if abs(r) <= granica]
        if len(nove) == len(obicne):
            break
        obicne = nove
    skokovi = [r for r in promene if abs(r) > granica]
    return {
        "sigma": statistics.pstdev(obicne) * math.sqrt(SATI_GODISNJE),
        "lambda": len(skokovi) / (len(promene) / SATI_GODISNJE),
        "skok_sr": statistics.fmean(skokovi) if skokovi else 0.0,
        "skok_st": statistics.pstdev(skokovi) if skokovi else 0.0,
    }


def dogadjaji(valuta):
    """Aktivni događaji oblika 'above ___ on <datum>' i 'What price will ... hit ...'."""
    iznad = re.compile(rf"^{valuta} above ___ on \w+ \d+\?$")
    dodir = re.compile(rf"^What price will {valuta} hit (in \w+|\w+ \d+-\d+|\w+ \d+-\w+ \d+)\?$")
    nadjeni = {}
    for upit in (f"{valuta} above", f"What price will {valuta} hit"):
        odgovor = preuzmi(POLYMARKET, q=upit, limit_per_type=50, events_status="active")
        for d in odgovor.get("events") or []:
            if iznad.match(d["title"]) or dodir.match(d["title"]):
                nadjeni[d["id"]] = d
    return sorted(nadjeni.values(), key=lambda d: (d["endDate"], d["title"]))


def redovi(dogadjaj, sada):
    """Tržišta jednog događaja koja još nisu rešena: (tip, prag, verovatnoća)."""
    izlaz = set()
    for t in dogadjaj["markets"]:
        if t.get("closed") or not t.get("outcomePrices"):
            continue
        oznaka = t["groupItemTitle"]
        prag = float(re.sub(r"[^\d.]", "", oznaka))
        tip = "gore" if "↑" in oznaka else "dole" if "↓" in oznaka else "iznad"
        izlaz.add((tip, prag, float(json.loads(t["outcomePrices"])[0])))
    kraj = datetime.fromisoformat(dogadjaj["endDate"].replace("Z", "+00:00"))
    return round((kraj - sada).total_seconds() / 60), sorted(izlaz)


def main():
    izlaz = sys.argv[1] if len(sys.argv) > 1 else "podaci/trzista.csv"
    sada = datetime.now(timezone.utc)
    linije = [
        f"# preuzeto {sada:%Y-%m-%d %H:%M} UTC; izvori: Polymarket (tržišta), Binance (cene)",
        "# dogadjaj;cena;koraka;sigma;lambda;skok_sr;skok_st;tip;prag;trziste",
    ]
    for valuta, simbol in VALUTE.items():
        p = proceni(cene_po_satu(simbol))
        cena = float(preuzmi(BINANCE, symbol=simbol, interval="1m", limit=1)[0][4])
        print(f"{valuta}: cena {cena:.2f}, " + ", ".join(f"{k} {v:.4f}" for k, v in p.items()))
        for d in dogadjaji(valuta):
            minuta, trzista = redovi(d, sada)
            if not 60 <= minuta <= NAJVISE_DANA * 1440 or not trzista:
                continue
            naziv = d["title"].rstrip("?").replace(" ___", "")
            print(f"  {naziv}: {minuta} min, {len(trzista)} tržišta")
            for tip, prag, verovatnoca in trzista:
                linije.append(
                    f"{naziv};{cena:.2f};{minuta};{p['sigma']:.6f};{p['lambda']:.4f};"
                    f"{p['skok_sr']:.6f};{p['skok_st']:.6f};{tip};{prag:g};{verovatnoca:g}"
                )
    with open(izlaz, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(linije) + "\n")


if __name__ == "__main__":
    main()
