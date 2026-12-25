CC      = gcc
CFLAGS  = -std=gnu11 -O3 -march=native -ffp-contract=off -fno-math-errno -Wall -Wextra
LDLIBS  = -lm
IZLAZ   = izgradnja
ZAJEDNO = src/model.c src/model.h src/slucajni.h

PODACI  = podaci/trzista.csv
PUTANJA = 10000

all: $(IZLAZ)/sekvencijalno

$(IZLAZ):
	mkdir -p $@

$(IZLAZ)/sekvencijalno: src/sekvencijalno.c src/simulacija.c $(ZAJEDNO) | $(IZLAZ)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDLIBS)

$(IZLAZ)/provera: testovi/provera.c src/simulacija.c $(ZAJEDNO) | $(IZLAZ)
	$(CC) $(CFLAGS) -fopenmp $(filter %.c,$^) -o $@ $(LDLIBS)

pokreni: $(IZLAZ)/sekvencijalno
	$(IZLAZ)/sekvencijalno $(PODACI) $(PUTANJA)

provera: $(IZLAZ)/provera
	$(IZLAZ)/provera

clean:
	rm -rf $(IZLAZ)

.PHONY: all pokreni provera clean
