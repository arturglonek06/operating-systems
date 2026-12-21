CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -O2

all: zadanie4

zadanie4: zadanie4.cpp monitor.h
	$(CXX) $(CXXFLAGS) zadanie4.cpp -pthread -o zadanie4

clean:
	rm -f zadanie4

.PHONY: all clean
