CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -pipe -Iinclude
LDLIBS = -static -lbcrypt -lws2_32 -lshell32
CORE = src/model.o src/store.o src/ledger.o
APP = $(CORE) src/console.o src/main.o src/api.o src/web.o
HEADERS = $(wildcard include/*.hpp)

.PHONY: all test
all: mpds.exe

# Explicit relative object paths avoid non-ASCII Windows temporary paths.
%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

mpds.exe: $(APP)
	$(CXX) $(APP) -o $@ $(LDLIBS)

test: tests.exe
	./tests.exe

tests.exe: $(CORE) tests/ledger_test.o
	$(CXX) $^ -o $@ $(LDLIBS)
