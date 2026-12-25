CC      = gcc
MPICC   = mpicc
CFLAGS  = -std=gnu11 -O3 -march=native -ffp-contract=off -fno-math-errno -Wall -Wextra
LDLIBS  = -lm
IZLAZ   = izgradnja

JEZGRA    = src/model.c src/simulacija.c src/simulacija_simd.c
ZAGLAVLJA = src/model.h src/slucajni.h src/program.h src/niti.h

PODACI  = podaci/trzista.csv
PUTANJA = 10000
NITI    = 4
PROCESA = 4

all: $(IZLAZ)/sekvencijalno $(IZLAZ)/openmp $(IZLAZ)/mpi

$(IZLAZ):
	mkdir -p $@

$(IZLAZ)/sekvencijalno: src/sekvencijalno.c src/program.c $(JEZGRA) $(ZAGLAVLJA) | $(IZLAZ)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDLIBS)

$(IZLAZ)/openmp: src/openmp.c src/niti.c src/program.c $(JEZGRA) $(ZAGLAVLJA) | $(IZLAZ)
	$(CC) $(CFLAGS) -fopenmp $(filter %.c,$^) -o $@ $(LDLIBS)

$(IZLAZ)/mpi: src/mpi.c src/niti.c src/program.c $(JEZGRA) $(ZAGLAVLJA) | $(IZLAZ)
	$(MPICC) $(CFLAGS) -fopenmp $(filter %.c,$^) -o $@ $(LDLIBS)

$(IZLAZ)/provera: testovi/provera.c $(JEZGRA) $(ZAGLAVLJA) | $(IZLAZ)
	$(CC) $(CFLAGS) -fopenmp $(filter %.c,$^) -o $@ $(LDLIBS)

sekvencijalno: $(IZLAZ)/sekvencijalno
	$< $(PODACI) $(PUTANJA)

simd: $(IZLAZ)/sekvencijalno
	$< $(PODACI) $(PUTANJA) simd

openmp: $(IZLAZ)/openmp
	OMP_NUM_THREADS=$(NITI) $< $(PODACI) $(PUTANJA)

mpi: $(IZLAZ)/mpi
	mpirun -np $(PROCESA) $< $(PODACI) $(PUTANJA)

# Poredi simulaciju sa formulama, a zatim sve verzije medjusobno.
provera: $(IZLAZ)/provera all
	$(IZLAZ)/provera
	bash skripte/uporedi.sh

merenja: all
	bash skripte/merenja.sh

clean:
	rm -rf $(IZLAZ)

.PHONY: all sekvencijalno simd openmp mpi provera merenja clean
