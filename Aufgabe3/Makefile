# Die unveraenderten Board-, RLE- und Life-Dateien stammen aus Aufgabe 2.
MPICXX ?= mpic++
BASE ?= ../Aufgabe2
CXXFLAGS ?= -std=c++11 -O2 -Wall -Wextra -pedantic
COMMON = $(BASE)/src/board/LocalBoard.cc $(BASE)/src/io/Rle.cc $(BASE)/src/simulation/Life.cc
HEADERS = $(BASE)/include/board/Board.h $(BASE)/include/board/LocalBoard.h $(BASE)/include/io/Rle.h $(BASE)/include/simulation/Life.h
.PHONY: all clean test
all: bin/gol_mpi
bin/gol_mpi: src/mpi_life.cc $(COMMON) $(HEADERS)
	mkdir -p bin
	$(MPICXX) $(CXXFLAGS) -I$(BASE)/include src/mpi_life.cc $(COMMON) -o $@
test: all
	$(MAKE) -C $(BASE) bin/local
	python3 tests/test_mpi.py --base $(BASE)
clean:
	rm -rf bin
