#!/bin/bash
# Proverava da sve verzije daju potpuno isti broj pogodaka kao sekvencijalna.
# Broj putanja namerno nije deljiv sa brojem SIMD staza, niti i procesa.
cd "$(dirname "$0")/.." || exit 1
P=${1:-1003}
D=podaci/trzista.csv
PRIV=$(mktemp -d)
trap 'rm -rf "$PRIV"' EXIT

rezultat() { grep -vE '^(putanja|racunanje)' ; }

izgradnja/sekvencijalno $D "$P" skalarno | rezultat > "$PRIV/ocekivano"
[ "$(wc -l < "$PRIV/ocekivano")" -gt 100 ] || { echo "LOSE sekvencijalna verzija nema ispis"; exit 1; }

lose=0
proveri() {
    local opis=$1; shift
    if "$@" 2> "$PRIV/greske" | rezultat | cmp -s - "$PRIV/ocekivano"; then
        echo "OK   $opis"
    else
        echo "LOSE $opis"; cat "$PRIV/greske"; lose=1
    fi
}

MPI="mpirun --oversubscribe -np"
proveri "simd"                       izgradnja/sekvencijalno $D "$P" simd
proveri "ilp"                        izgradnja/sekvencijalno $D "$P" ilp
proveri "openmp, 3 niti, skalarno"   env OMP_NUM_THREADS=3 izgradnja/openmp $D "$P" skalarno
proveri "openmp, 8 niti, simd"       env OMP_NUM_THREADS=8 izgradnja/openmp $D "$P" simd
proveri "openmp, 8 niti, static"     env OMP_NUM_THREADS=8 OMP_SCHEDULE=static izgradnja/openmp $D "$P" ilp
proveri "mpi, 1 proces"              $MPI 1 izgradnja/mpi $D "$P" simd
proveri "mpi, 3 procesa"             $MPI 3 izgradnja/mpi $D "$P" simd
proveri "mpi, 8 procesa"             $MPI 8 izgradnja/mpi $D "$P" ilp
proveri "mpi, 2 procesa po 2 niti"   env OMP_NUM_THREADS=2 $MPI 2 --bind-to none izgradnja/mpi $D "$P" simd
exit $lose
