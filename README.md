# Monte Karlo procena verovatnoća na tržištima predviđanja

Projekat iz predmeta Računarski sistemi visokih performansi (FTN, 2026/27).

Na tržištu predviđanja cena odgovora „da“ je procena verovatnoće da će se nešto desiti.
Program za tržišta o ceni Bitcoin-a i Ethereum-a računa tu verovatnoću simulacijom i
poredi je sa cenom na Polymarket-u. Podržane su dve vrste pitanja:

- `iznad`: da li će cena u zadatom trenutku biti iznad praga;
- `gore` i `dole`: da li će cena do kraja perioda bar jednom dotaći viši, odnosno niži prag.

## Model

Tržišta se rešavaju po jednominutnim svećama sa Binance-a, pa je korak simulacije jedan minut.
U svakom koraku logaritam cene dobija mali slučajan pomeraj, a ponekad i skok (Mertonov model).
Volatilnost i skokovi se procenjuju iz cena po satu za poslednjih 60 dana. Verovatnoća je udeo
simuliranih putanja u kojima se događaj desio.

Generator slučajnih brojeva svake putanje zavisi samo od semena i rednog broja putanje. Zato
rezultat ne zavisi od toga kako je posao podeljen.

## Pokretanje

Potrebni su `gcc` i `make` na Linux-u i procesor sa AVX2 instrukcijama.

```bash
make                          # prevodi program
make pokreni PUTANJA=10000    # sekvencijalna verzija
make provera                  # poredi simulaciju sa tačnim formulama
python3 skripte/preuzmi_podatke.py   # preuzima sveže podatke (opciono)
```

## Struktura

| Putanja | Sadržaj |
|---|---|
| `src/slucajni.h` | generator slučajnih brojeva, logaritam, sinus i kosinus |
| `src/model.c` | učitavanje podataka, parametri modela, ispis |
| `src/simulacija.c` | skalarna simulacija putanja |
| `src/sekvencijalno.c` | sekvencijalni program |
| `testovi/provera.c` | poređenje sa slučajevima koji imaju tačnu formulu |
| `skripte/preuzmi_podatke.py` | preuzimanje tržišta i cena |
| `podaci/trzista.csv` | snimak tržišta od 25. 12. 2026. |

SIMD, OpenMP i MPI verzije su u izradi.
