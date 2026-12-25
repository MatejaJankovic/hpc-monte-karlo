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
sve verzije daju potpuno isti broj pogodaka, bez obzira na broj niti i procesa.

## Verzije

| Verzija | Kako deli posao |
|---|---|
| sekvencijalna | jedna putanja za drugom |
| SIMD (AVX2) | osam putanja odjednom, po jedna u svakoj stazi registra |
| OpenMP | blokovi od 64 putanje raspoređuju se dinamički na niti |
| MPI | svaki proces dobija jednak deo putanja, a rezultati se sabiraju sa `MPI_Reduce` |
| hibridna | MPI procesi, a unutar svakog OpenMP niti |

SIMD nije poseban program, već jezgro simulacije koje mogu da koriste svi programi. Jezgro se
bira trećim argumentom: `skalarno`, `simd` ili `ilp` (dve grupe od po osam putanja).

## Pokretanje

Potrebni su Linux i procesor sa AVX2 i FMA instrukcijama.

```bash
sudo apt install gcc make openmpi-bin libopenmpi-dev

make                                  # prevodi sve verzije
make sekvencijalno PUTANJA=2000
make simd   PUTANJA=10000
make openmp PUTANJA=10000 NITI=8
make mpi    PUTANJA=10000 PROCESA=4
make provera                          # tačnost prema formulama i poređenje verzija
make merenja                          # meri ubrzanja i piše rezultati/merenja.csv
```

Program može i direktno da se pokrene, na primer hibridno sa dva procesa po dve niti:

```bash
OMP_NUM_THREADS=2 mpirun -np 2 --bind-to none izgradnja/mpi podaci/trzista.csv 10000 simd
```

Sveži podaci se preuzimaju sa `python3 skripte/preuzmi_podatke.py`.

## Struktura

| Putanja | Sadržaj |
|---|---|
| `src/slucajni.h` | generator slučajnih brojeva, logaritam, sinus i kosinus |
| `src/model.c` | učitavanje podataka i parametri modela |
| `src/simulacija.c` | skalarno jezgro simulacije |
| `src/simulacija_simd.c` | AVX2 jezgro |
| `src/niti.c` | OpenMP podela posla, koju koristi i MPI program |
| `src/sekvencijalno.c`, `src/openmp.c`, `src/mpi.c` | programi |
| `src/program.c` | argumenti i ispis |
| `testovi/provera.c` | poređenje sa slučajevima koji imaju tačnu formulu |
| `skripte/` | preuzimanje podataka, poređenje verzija i merenja |
| `podaci/trzista.csv` | snimak tržišta od 25. 12. 2026. |
