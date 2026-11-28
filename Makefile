CXX      ?= g++
CXXFLAGS  = -std=c++17 -O2 -Wall -Wextra -Wpedantic
PREFIX   ?= /usr/local
BINDIR   := $(DESTDIR)$(PREFIX)/bin

all: hexpeek

hexpeek: main.cpp hexdump.cpp hexdump.h
	$(CXX) $(CXXFLAGS) -o hexpeek main.cpp hexdump.cpp

test_hexdump: test_hexdump.cpp hexdump.cpp hexdump.h
	$(CXX) $(CXXFLAGS) -o test_hexdump test_hexdump.cpp hexdump.cpp

test: hexpeek test_hexdump
	./test_hexdump
	bash tests/cli_test.sh

install: hexpeek
	install -d $(BINDIR)
	install -m 755 hexpeek $(BINDIR)/hexpeek

clean:
	rm -f hexpeek test_hexdump *.o

.PHONY: all test install clean
