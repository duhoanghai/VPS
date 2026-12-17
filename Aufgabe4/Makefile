# Aufgabe 4 ist unabhängig von den Makefiles aus Aufgabe 1-3.
CXX = g++
MPICXX ?= mpic++
TACO_INCLUDE ?= /opt/taco/include

CPPFLAGS += -Iinclude
CXXFLAGS ?= -std=c++11 -O2 -Wall -Wextra
TACO_FLAGS ?= -DTACO_MPI -DTACO_UCONTEXT -D_XOPEN_SOURCE

# TACO überträgt Funktionszeiger. Unter Linux sollen daher die
# Textsegmente des Programms nicht an zufälligen Adressen liegen.
ifeq ($(shell uname -s),Linux)
TACO_PIE_FLAGS ?= -fno-pie -no-pie
else
TACO_PIE_FLAGS ?=
endif

CORE = src/board/LocalBoard.cc src/io/Rle.cc src/simulation/Life.cc \
       src/simulation/SharedBoard.cc src/simulation/Slice.cc src/simulation/Options.cc
HEADERS = $(shell find include -name '*.h')
TACO_SRC = src/main.cc src/taco_life/TacoClient.cc src/taco_life/Coordinator.cc

.PHONY: all taco local test test-taco clean
all: taco
taco: bin/gol_taco
local: bin/gol_local

bin/gol_taco: $(CORE) $(TACO_SRC) $(HEADERS)
	@mkdir -p bin
	@test -f "$(TACO_INCLUDE)/taco/tacoMain.h" || { echo "TACO-Header fehlen: $(TACO_INCLUDE)/taco/tacoMain.h"; echo "Auf Hive bauen oder TACO_INCLUDE setzen."; exit 1; }
	$(MPICXX) $(CPPFLAGS) -I$(TACO_INCLUDE) $(CXXFLAGS) $(TACO_FLAGS) $(TACO_PIE_FLAGS) $(CORE) $(TACO_SRC) $(LDFLAGS) -o $@

bin/gol_local: $(CORE) src/local_main.cc $(HEADERS)
	@mkdir -p bin
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CORE) src/local_main.cc $(LDFLAGS) -o $@

bin/test_life: $(CORE) tests/test_life.cc $(HEADERS)
	@mkdir -p bin
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CORE) tests/test_life.cc -o $@

bin/test_slices: $(CORE) tests/test_slices.cc $(HEADERS)
	@mkdir -p bin
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(CORE) tests/test_slices.cc -o $@

test: bin/test_life bin/test_slices local
	./bin/test_life
	./bin/test_slices

# Echter Integrationstest: benötigt TACO und MPI auf Hive.
test-taco: taco local
	python3 tests/test_taco.py

clean:
	rm -rf bin
