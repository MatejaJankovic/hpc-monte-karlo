#!/bin/bash
# Meri sve verzije i pise rezultati/merenja.csv.
# Upotreba: skripte/merenja.sh [broj_ponavljanja]
#
# Merenja idu u krug (sva podesavanja, pa opet sva), da zagrevanje procesora ne
# bi pogodilo samo jedno podesavanje. Skalarno jezgro dobija manje putanja da bi
# merenja trajala slicno; zato se porede brzine (koraci u sekundi), a ne vremena.
cd "$(dirname "$0")/.." || exit 1
PONAVLJANJA=${1:-3}
D=podaci/trzista.csv
IZLAZ=rezultati/merenja.csv
declare -A PUTANJA=([skalarno]=1024 [simd]=8192 [ilp]=8192)
SLABO=2048 # putanja po niti kod slabog skaliranja

# Broj niti i procesa: 1, 2, 4... do broja logickih jezgara racunara.
LOGICKIH=${LOGICKIH:-$(nproc)}
BROJEVI=()
for ((n = 1; n <= LOGICKIH; n *= 2)); do BROJEVI+=("$n"); done

mkdir -p rezultati
echo "ponavljanje;grupa;jezgro;procesa;niti;raspored;putanja;vreme;brzina" > "$IZLAZ"

# zapisi <grupa> <jezgro> <procesa> <niti> <raspored> <putanja> <komanda...>
zapisi() {
    local grupa=$1 jezgro=$2 procesa=$3 niti=$4 raspored=$5 putanja=$6 red
    shift 6
    red=$("$@" "$D" "$putanja" "$jezgro" | grep '^putanja:')
    [ -n "$red" ] || { echo "Neuspelo merenje: $*" >&2; exit 1; }
    echo "$r;$grupa;$jezgro;$procesa;$niti;$raspored;$putanja;$(sed -E \
        's/.*vreme: ([0-9.]+) s +brzina: ([0-9.]+).*/\1;\2/' <<< "$red")" >> "$IZLAZ"
}

niti() { echo "env OMP_NUM_THREADS=$1 OMP_PLACES=cores OMP_PROC_BIND=spread"; }
procesi() {
    if [ "$1" -gt 4 ]; then echo "mpirun --use-hwthread-cpus -np $1"; else echo "mpirun -np $1"; fi
}

for r in $(seq "$PONAVLJANJA"); do
    for j in skalarno simd ilp; do
        zapisi jezgro $j 1 1 - "${PUTANJA[$j]}" izgradnja/sekvencijalno
    done
    for j in skalarno simd; do
        for n in "${BROJEVI[@]}"; do
            zapisi openmp $j 1 $n dynamic "${PUTANJA[$j]}" $(niti $n) izgradnja/openmp
            zapisi mpi $j $n 1 - "${PUTANJA[$j]}" $(procesi $n) izgradnja/mpi
        done
    done
    for n in "${BROJEVI[@]}"; do
        [ "$n" -ge 4 ] || continue
        zapisi raspored simd 1 $n static "${PUTANJA[simd]}" $(niti $n) OMP_SCHEDULE=static izgradnja/openmp
    done
    for n in "${BROJEVI[@]}"; do
        [ "$n" -ge 4 ] || continue
        zapisi hibrid simd 2 $((n / 2)) dynamic "${PUTANJA[simd]}" env OMP_NUM_THREADS=$((n / 2)) mpirun -np 2 --bind-to none izgradnja/mpi
    done
    for n in "${BROJEVI[@]}"; do
        zapisi slabo simd 1 $n dynamic $((SLABO * n)) $(niti $n) izgradnja/openmp
    done
done
python3 skripte/tabela.py "$IZLAZ"
