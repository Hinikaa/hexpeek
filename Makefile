CXX ?= g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra

hexpeek: main.cpp hexdump.cpp hexdump.h
	$(CXX) $(CXXFLAGS) -o hexpeek main.cpp hexdump.cpp

test_hexdump: test_hexdump.cpp hexdump.cpp hexdump.h
	$(CXX) $(CXXFLAGS) -o test_hexdump test_hexdump.cpp hexdump.cpp

test: test_hexdump
	./test_hexdump

clean:
	rm -f hexpeek test_hexdump

.PHONY: test clean
