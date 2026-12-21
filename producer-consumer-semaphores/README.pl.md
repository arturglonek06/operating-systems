# SOI – zadanie 4: producenci i konsumenci z semaforami

## Treść
Bufor 9-elementowy FIFO. Dwóch konsumentów i dwóch producentów.
Producent A produkuje literę A, producent B produkuje literę B.
Producent A może zapisywać elementy do bufora jedynie, gdy ich liczba jest mniejsza niż 5.
Producent B może zapisywać elementy do bufora jedynie, gdy ich liczba jest większa niż 3.

Wymagania prowadzącego: synchronizacja tylko semaforami (operacje `p` i `v`, klasa `Semaphore`
z materiałów), wątki, zmienne globalne.

## Pliki
| plik | zawartość |
|---|---|
| `zadanie4.cpp` | rozwiązanie + kontrola poprawności i statystyki |
| `semaphore.h` | klasa `Semaphore` z kursu, bez zmian (semafory POSIX `sem_init`/`sem_wait`/`sem_post`) |
| `makefile` | `make`, `make test`, `make clean` |

## Uruchomienie (Linux)
```
make
./zadanie4 [sekundy] [opozn_A_ms] [opozn_B_ms] [opozn_K_ms] [-v]
make test        # 6 scenariuszy testowych
```
Opóźnienia to maksymalne losowe czasy produkcji/konsumpcji (wykonywane poza sekcją krytyczną).
`-v` wypisuje stan bufora po każdej operacji, np.:
```
### A zapis  4 [A,A,A,A]  czeka A=0 B=1 K=2
### B zapis  5 [A,A,A,A,B]  czeka A=0 B=0 K=2
### K2 odczyt 4 [A,A,A,B]  czeka A=0 B=0 K=1
```

## Idea rozwiązania
Zwykłe semafory zliczające (`pelne`/`puste`) tu nie wystarczą: warunki obu producentów to progi
na **wspólnym** liczniku `count` (B musiałby mieć semafor z wartością początkową −3, a każdy
zapis B zmieniałby warunek dla A). Dlatego zastosowano **przekazywanie sekcji krytycznej**
(*passing the baton*):

- `mutex` – wejście do sekcji krytycznej,
- `semA`, `semB`, `semK` – prywatne semafory (wartość początkowa 0), na których czeka proces danego typu,
- `czekaA`, `czekaB`, `czekaK` – liczba czekających; zwykłe `int`-y chronione sekcją krytyczną
  (wartości semafora nie da się odczytać).

Proces, który nie może wykonać operacji, zwiększa swój licznik **przed** `mutex.v()` (inaczej
sygnał mógłby się zgubić) i zasypia na swoim semaforze. Proces kończący operację wywołuje
`obudz()`: budzi jeden czekający proces, który *teraz* może działać, i przekazuje mu sekcję
krytyczną (nie zwalnia `mutex`), a jeśli takiego nie ma – zwalnia `mutex`. Licznik czekających
zmniejsza budzący (przed `v`).

```
bool mozeA() { return count < 5; }
bool mozeB() { return count > 3 && count < N && czekaA == 0; }
bool mozeK() { return count > 0 && !(czekaB > 0 && count <= 3); }

void obudz() {
    if      (czekaA > 0 && mozeA()) { czekaA--; semA.v(); }
    else if (czekaB > 0 && mozeB()) { czekaB--; semB.v(); }
    else if (czekaK > 0 && mozeK()) { czekaK--; semK.v(); }
    else                              mutex.v();
}

ProducentA:  mutex.p(); if (!mozeA()) { czekaA++; mutex.v(); semA.p(); }
             wstaw('A'); obudz();
ProducentB:  mutex.p(); if (!mozeB()) { czekaB++; mutex.v(); semB.p(); }
             wstaw('B'); obudz();
Konsument:   mutex.p(); if (!mozeK()) { czekaK++; mutex.v(); semK.p(); }
             x = pobierz(); obudz(); konsumuj(x);
```

## Uzasadnienie poprawności
- **Wzajemne wykluczanie** – w każdej chwili sekcję krytyczną ma dokładnie jeden wątek: albo ten,
  który zrobił `mutex.p()`, albo ten, któremu przekazano ją przez `semX.v()`; `mutex` jest
  zwalniany tylko wtedy, gdy nikt jej nie przejmuje.
- **Warunki zadania** – wątek budzony jest tylko wtedy, gdy jego warunek jest spełniony, a ponieważ
  przejmuje sekcję krytyczną bez jej zwalniania, nikt nie zmieni `count` przed jego operacją.
  `B` sprawdza dodatkowo `count < 9` (pełny bufor), konsument `count > 0`.
- **Brak zakleszczenia** – przy `count ≤ 4` zawsze może pisać A, przy `count ≥ 5` zawsze mogą
  pobierać konsumenci (B nie blokuje ich powyżej 3), więc zawsze ktoś może wykonać ruch.
- **Brak zagłodzenia między typami** –
  - A ma pierwszeństwo w `obudz()`, a B nie pisze, gdy czeka A (inaczej B mógłby utrzymywać
    `count ≥ 5` i zagłodzić A);
  - gdy B czeka przy `count ≤ 3`, konsumenci nie pobierają – licznik może tylko rosnąć (dzięki A),
    aż przekroczy 3 i B dostanie swoją kolej (inaczej szybcy konsumenci mogliby trzymać bufor
    poniżej 4 i zagłodzić B).
- Bezpieczeństwo nie zależy od kolejności budzenia przez semafor (każdy typ producenta to jeden
  wątek; dwaj konsumenci są wymienni), więc rozwiązanie działa też na semaforach POSIX, które nie
  gwarantują FIFO.

## Testy
Program działa w nieskończonych pętlach przez zadany czas, potem `main` wchodzi do sekcji
krytycznej (co „zamraża” pozostałe wątki), sprawdza stan i kończy. W trakcie, w sekcji krytycznej,
sprawdzane jest:
- A zapisuje tylko przy `count < 5`, B tylko przy `3 < count < 9`, konsument nie pobiera z pustego bufora,
- kolejność FIFO (każdy element ma numer kolejny wstawienia; pobierane muszą iść po kolei),
- bilans: wyprodukowane − pobrane = `count`,
- postęp: każdy z 4 wątków wykonał przynajmniej jedną operację (brak zagłodzenia);
  wypisywany jest też najdłuższy czas oczekiwania każdego typu.

Środowisko testowe: Docker, obraz `gcc:14` (Debian, g++ 14.4, jądro Linux 6.8), 2 rdzenie.
Kompilacja z `-Wall -Wextra` bez ostrzeżeń. Wyniki `make test` (3 s na scenariusz, aarch64):

| scenariusz | opóźn. A/B/K [ms] | zapisy A | zapisy B | `count` przy zapisie B | wynik |
|---|---|---|---|---|---|
| 1. pełna rywalizacja | 0/0/0 | 145 304 | 9 007 | 4–8 | OK |
| 2. wolni konsumenci (bufor się zapełnia) | 0/0/20 | 107 | 416 | 5–8 | OK |
| 3. wolni producenci (bufor prawie pusty) | 20/20/0 | 241 | 53 | 4 | OK |
| 4. wolny A | 40/0/5 | 108 | 1 922 | 4–8 | OK |
| 5. wolny B | 0/40/5 | 1 928 | 131 | 5 | OK |
| 6. podgląd `-v` | 50/50/50 | 35 | 16 | 4–5 | OK |

Histogramy potwierdzają warunki: A pisał wyłącznie przy `count` 0–4, B wyłącznie przy 4–8.
W scenariuszu 3 widać działanie ochrony B: mimo szybkich konsumentów B regularnie pisze
(konsumenci czekają, aż A dobije bufor do 4).

Dodatkowo:
- `make test` na x86_64 (emulacja `--platform linux/amd64`) – wszystkie scenariusze OK,
- po 10 powtórzeń (2 s, opóźnienia 0 i 1 ms) przy 1 i 2 rdzeniach – wszystkie OK,
- ThreadSanitizer (`-fsanitize=thread`, 5 scenariuszy) – 0 wykrytych wyścigów na danych.

Uwaga: w scenariuszu 1 B czekał najdłużej ok. 350 ms. Nie jest to zagłodzenie (B wykonał
~9 tys. zapisów), tylko skutek tego, że semafory POSIX w Linuksie nie są FIFO – wątek, który
właśnie zrobił `mutex.v()`, często od razu ponownie wygrywa `mutex.p()`. Ochrona przed
zagłodzeniem opisana wyżej działa w pełni przy założeniu semaforów silnych (FIFO).
