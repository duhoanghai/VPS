# Eigenstaendiger Build; Socket-Version nur fuer den Performancevergleich.
CXX ?= g++
MPICXX ?= mpic++
CXXFLAGS ?= -std=c++11 -O2 -Wall -Wextra -pedantic
COMMON = src/board/LocalBoard.cc src/io/Rle.cc src/simulation/Life.cc
# MPI-Dateien explizit auffuehren, damit die Module im Build sichtbar sind.
MPI_SRC = src/main.cc \
          src/mpi/BoardServer.cc src/mpi/ServerRequests.cc \
          src/mpi/LifeClient.cc src/mpi/ClientCells.cc \
          src/mpi/Message.cc src/mpi/Options.cc
HEADERS = $(wildcard include/*/*.h)
BASE_HEADERS = $(wildcard baseline/include/*.h)
NETWORK = baseline/src/UDPNetwork.cc baseline/src/TCPNetwork.cc
.PHONY: all baseline test clean
all: bin/gol_mpi bin/local
baseline: bin/server bin/client
bin:
	mkdir -p $@
bin/gol_mpi: $(MPI_SRC) $(COMMON) $(HEADERS) | bin
	$(MPICXX) $(CPPFLAGS) $(CXXFLAGS) -Iinclude $(filter %.cc,$^) $(LDFLAGS) -o $@
bin/local: src/local.cc $(COMMON) $(HEADERS) | bin
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Iinclude $(filter %.cc,$^) $(LDFLAGS) -o $@
bin/server: baseline/src/server.cc baseline/src/BoardServer.cc $(NETWORK) $(COMMON) $(HEADERS) $(BASE_HEADERS) | bin
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Iinclude -Ibaseline/include $(filter %.cc,$^) $(LDFLAGS) -pthread -o $@
bin/client: baseline/src/client.cc baseline/src/LifeClient.cc $(NETWORK) $(BASE_HEADERS) | bin
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Ibaseline/include $(filter %.cc,$^) $(LDFLAGS) -pthread -o $@
test: all
	python3 tests/test_mpi.py
clean:
	rm -rf bin
