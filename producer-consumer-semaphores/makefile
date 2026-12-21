CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2

all: zadanie4

zadanie4: zadanie4.cpp semaphore.h
	$(CXX) $(CXXFLAGS) zadanie4.cpp -lpthread -o zadanie4

clean:
	rm -f zadanie4

# Scenariusze testowe: ./zadanie4 <sekundy> <opozn_A_ms> <opozn_B_ms> <opozn_K_ms>
test: zadanie4
	@printf '\n>>> 1. Pelna rywalizacja (bez opoznien)\n'
	./zadanie4 3 0 0 0
	@printf '\n>>> 2. Szybcy producenci, wolni konsumenci (bufor sie zapelnia)\n'
	./zadanie4 3 0 0 20
	@printf '\n>>> 3. Wolni producenci, szybcy konsumenci (bufor prawie pusty)\n'
	./zadanie4 3 20 20 0
	@printf '\n>>> 4. Wolny producent A (B moze pisac tylko po dostawach A)\n'
	./zadanie4 3 40 0 5
	@printf '\n>>> 5. Wolny producent B\n'
	./zadanie4 3 0 40 5
	@printf '\n>>> 6. Podglad dzialania (krotko, z wypisywaniem bufora)\n'
	./zadanie4 1 50 50 50 -v

.PHONY: all clean test
