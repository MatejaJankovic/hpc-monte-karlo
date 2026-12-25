/* MPI verzija. Uz OMP_NUM_THREADS > 1 svaki proces koristi i OpenMP niti, pa je
 * program hibridan; bez te promenljive proces ima jednu nit. */
#include <mpi.h>
#include <omp.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "niti.h"

/* Izvedeni tip koji opisuje strukturu Dogadjaj. */
static MPI_Datatype napravi_tip(void)
{
    int duzine[] = {MAX_NAZIV, 1, 1, 4, 1, MAX_TRZISTA, 2 * MAX_TRZISTA};
    MPI_Aint pomeraji[] = {offsetof(Dogadjaj, naziv),  offsetof(Dogadjaj, cena),
                           offsetof(Dogadjaj, koraka), offsetof(Dogadjaj, sigma),
                           offsetof(Dogadjaj, n),      offsetof(Dogadjaj, tip),
                           offsetof(Dogadjaj, prag)};
    MPI_Datatype tipovi[] = {MPI_CHAR, MPI_DOUBLE, MPI_INT,   MPI_DOUBLE,
                             MPI_INT,  MPI_INT,    MPI_DOUBLE};
    MPI_Datatype clan, tip;
    MPI_Type_create_struct(7, duzine, pomeraji, tipovi, &clan);
    MPI_Type_create_resized(clan, 0, sizeof(Dogadjaj), &tip);
    MPI_Type_commit(&tip);
    MPI_Type_free(&clan);
    return tip;
}

/* Prva putanja procesa: jednaki delovi, zaokruzeni na ceo blok. */
static long granica(long putanja, int proces, int procesa)
{
    long blokova = (putanja + BLOK - 1) / BLOK;
    long g = blokova * proces / procesa * BLOK;
    return g < putanja ? g : putanja;
}

int main(int argc, char *argv[])
{
    int nivo, rang, procesa, n = 0;
    MPI_Init_thread(&argc, &argv, MPI_THREAD_FUNNELED, &nivo);
    MPI_Comm_rank(MPI_COMM_WORLD, &rang);
    MPI_Comm_size(MPI_COMM_WORLD, &procesa);
    if (!getenv("OMP_NUM_THREADS") || nivo < MPI_THREAD_FUNNELED)
        omp_set_num_threads(1);

    Opcije o;
    Dogadjaj *d = NULL;
    if (procitaj_opcije(argc, argv, "simd", &o) != 0)
        MPI_Abort(MPI_COMM_WORLD, 1);

    /* Samo proces 0 cita datoteku, a zatim podatke salje svima. */
    if (rang == 0) {
        n = ucitaj(o.datoteka, &d);
        if (n <= 0)
            MPI_Abort(MPI_COMM_WORLD, 1);
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double pocetak = MPI_Wtime();

    MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);
    if (rang != 0)
        d = malloc((size_t)n * sizeof *d);
    Pogoci *moji = calloc((size_t)n, sizeof *moji);
    Pogoci *ukupno = calloc((size_t)n, sizeof *ukupno);
    if (!d || !moji || !ukupno) {
        perror("malloc");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    MPI_Datatype tip = napravi_tip();
    MPI_Bcast(d, n, tip, 0, MPI_COMM_WORLD);

    /* Svaki proces dobija jednak deo putanja svakog dogadjaja. */
    double pocetak_racuna = MPI_Wtime();
    izracunaj_nitima(d, n, &o, granica(o.putanja, rang, procesa),
                     granica(o.putanja, rang + 1, procesa), moji);
    double racun = MPI_Wtime() - pocetak_racuna;

    MPI_Reduce(moji, ukupno, n * MAX_TRZISTA, MPI_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
    double vreme = MPI_Wtime() - pocetak;

    /* Razlika izmedju najsporijeg i najbrzeg procesa pokazuje balans posla. */
    double najduze, najkrace;
    MPI_Reduce(&racun, &najduze, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    MPI_Reduce(&racun, &najkrace, 1, MPI_DOUBLE, MPI_MIN, 0, MPI_COMM_WORLD);

    if (rang == 0) {
        ispisi(d, n, ukupno, &o);
        printf("\nracunanje po procesu: najkrace %.4f s, najduze %.4f s", najkrace, najduze);
        ispisi_brzinu(d, n, &o, procesa, omp_get_max_threads(), vreme);
    }

    MPI_Type_free(&tip);
    free(ukupno);
    free(moji);
    free(d);
    MPI_Finalize();
    return 0;
}
