// SOI - zadanie 4: producenci i konsumenci, synchronizacja semaforami
//
// Bufor 9-elementowy FIFO. Dwoch konsumentow i dwoch producentow.
// Producent A produkuje litere A, producent B produkuje litere B.
// Producent A moze zapisywac elementy do bufora jedynie, gdy ich liczba jest mniejsza niz 5.
// Producent B moze zapisywac elementy do bufora jedynie, gdy ich liczba jest wieksza niz 3.
//
// Technika: przekazywanie sekcji krytycznej (passing the baton).
//  - mutex            - wejscie do sekcji krytycznej,
//  - semA, semB, semK - prywatne semafory, na ktorych czekaja procesy danego typu,
//  - czekaA/B/K       - liczniki czekajacych (zwykle int-y, chronione sekcja krytyczna).
// Proces, ktory nie moze wykonac operacji, zwieksza licznik, oddaje mutex i
// zasypia na swoim semaforze. Proces wychodzacy z sekcji krytycznej (obudz())
// albo budzi JEDEN czekajacy proces, ktory moze teraz dzialac, przekazujac mu
// sekcje krytyczna (mutex NIE jest zwalniany), albo - gdy takiego nie ma -
// zwalnia mutex.
//
// Uzycie:  ./zadanie4 [sekundy] [opozn_A_ms] [opozn_B_ms] [opozn_K_ms] [-v]
//   opoznienia to maksymalne losowe czasy produkcji / konsumpcji (poza sekcja
//   krytyczna), -v wypisuje stan bufora po kazdej operacji.

#include <iostream>
#include <string>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <unistd.h>
#include <pthread.h>
#include "semaphore.h"

typedef std::chrono::steady_clock Zegar;

int const N = 9;                 // rozmiar bufora
int const threadsCount = 4;      // A, B, K1, K2

struct Element
{
	char litera;
	long nr;                     // numer kolejny wstawienia - do sprawdzania FIFO
};

// ---------------- dane wspoldzielone (dostep tylko w sekcji krytycznej) ----------------
Element bufor[N];
int we = 0, wy = 0, count = 0;
int czekaA = 0, czekaB = 0, czekaK = 0;

Semaphore mutex(1);
Semaphore semA(0), semB(0), semK(0);

// ---------------- statystyki i kontrola poprawnosci (tez w sekcji krytycznej) ----------
long nastepnyNr = 0;             // numer, ktory dostanie kolejny wstawiony element
long oczekiwanyNr = 0;           // numer, ktory powinien zostac pobrany jako nastepny
long wyprodukowaneA = 0, wyprodukowaneB = 0;
long pobrane[2] = { 0, 0 };
long histA[N + 1] = { 0 };       // stan licznika count w chwili zapisu przez A
long histB[N + 1] = { 0 };       // stan licznika count w chwili zapisu przez B
long bledy = 0;
double maxCzekanie[3] = { 0, 0, 0 };   // A, B, K - najdluzsze oczekiwanie na operacje [ms]
bool gadatliwy = false;

int opoznA = 0, opoznB = 0, opoznK = 0;

// ---------------- warunki ----------------
bool mozeA() { return count < 5; }
bool mozeB() { return count > 3 && count < N && czekaA == 0; }
bool mozeK() { return count > 0 && !(czekaB > 0 && count <= 3); }

// wolane z sekcja krytyczna "w reku" - przekazuje ja dalej albo zwalnia
void obudz()
{
	if      (czekaA > 0 && mozeA()) { czekaA--; semA.v(); }
	else if (czekaB > 0 && mozeB()) { czekaB--; semB.v(); }
	else if (czekaK > 0 && mozeK()) { czekaK--; semK.v(); }
	else                              mutex.v();
}

// ---------------- pomocnicze ----------------
void blad(const std::string & opis)
{
	++bledy;
	std::cout << "!!! BLAD: " << opis << " (count=" << count << ")\n";
}

void wypisz(const std::string & kto)
{
	if (!gadatliwy)
		return;
	std::cout << "### " << kto << " " << count << " [";
	for (int i = 0; i < count; ++i)
		std::cout << bufor[(wy + i) % N].litera << (i + 1 < count ? "," : "");
	std::cout << "]  czeka A=" << czekaA << " B=" << czekaB << " K=" << czekaK << "\n";
}

void opoznij(int maxMs, unsigned & ziarno)
{
	if (maxMs > 0)
		usleep((rand_r(&ziarno) % (maxMs + 1)) * 1000);
}

void zapiszCzekanie(int typ, Zegar::time_point start)
{
	double ms = std::chrono::duration<double, std::milli>(Zegar::now() - start).count();
	if (ms > maxCzekanie[typ])
		maxCzekanie[typ] = ms;
}

// wstawienie elementu - wolane w sekcji krytycznej
void wstaw(char litera)
{
	bufor[we].litera = litera;
	bufor[we].nr = nastepnyNr++;
	we = (we + 1) % N;
	count++;
}

// ---------------- watki ----------------
void* producentA(void*)
{
	unsigned ziarno = (unsigned)time(NULL) ^ 0xA;
	while (true)
	{
		opoznij(opoznA, ziarno);                 // "produkcja"
		Zegar::time_point start = Zegar::now();

		mutex.p();
		if (!mozeA()) { czekaA++; mutex.v(); semA.p(); }

		// --- sekcja krytyczna ---
		zapiszCzekanie(0, start);
		if (!(count < 5)) blad("A zapisuje przy count >= 5");
		histA[count]++;
		wstaw('A');
		wyprodukowaneA++;
		wypisz("A zapis ");
		obudz();
	}
	return NULL;
}

void* producentB(void*)
{
	unsigned ziarno = (unsigned)time(NULL) ^ 0xB;
	while (true)
	{
		opoznij(opoznB, ziarno);
		Zegar::time_point start = Zegar::now();

		mutex.p();
		if (!mozeB()) { czekaB++; mutex.v(); semB.p(); }

		zapiszCzekanie(1, start);
		if (!(count > 3)) blad("B zapisuje przy count <= 3");
		if (!(count < N)) blad("B zapisuje do pelnego bufora");
		histB[count]++;
		wstaw('B');
		wyprodukowaneB++;
		wypisz("B zapis ");
		obudz();
	}
	return NULL;
}

void* konsument(void* arg)
{
	int id = (int)(long)arg;
	unsigned ziarno = (unsigned)time(NULL) ^ (0x100 + id);
	std::string nazwa = std::string("K") + char('1' + id) + " odczyt";
	while (true)
	{
		Zegar::time_point start = Zegar::now();

		mutex.p();
		if (!mozeK()) { czekaK++; mutex.v(); semK.p(); }

		zapiszCzekanie(2, start);
		if (!(count > 0)) blad("konsument pobiera z pustego bufora");
		Element x = bufor[wy];
		wy = (wy + 1) % N;
		count--;
		if (x.nr != oczekiwanyNr) blad("naruszona kolejnosc FIFO");
		oczekiwanyNr = x.nr + 1;
		pobrane[id]++;
		wypisz(nazwa);
		obudz();

		opoznij(opoznK, ziarno);                 // "konsumpcja" x
	}
	return NULL;
}

// ---------------- main ----------------
int main(int argc, char* argv[])
{
	int sekundy = 3;
	int liczby[4];
	int ile = 0;
	for (int i = 1; i < argc; ++i)
	{
		if (strcmp(argv[i], "-v") == 0)
			gadatliwy = true;
		else if (ile < 4)
			liczby[ile++] = atoi(argv[i]);
	}
	if (ile > 0) sekundy = liczby[0];
	if (ile > 1) opoznA = liczby[1];
	if (ile > 2) opoznB = liczby[2];
	if (ile > 3) opoznK = liczby[3];

	std::cout << "Czas: " << sekundy << " s, opoznienia [ms]: A=" << opoznA
	          << " B=" << opoznB << " K=" << opoznK << "\n";

	pthread_t tid[threadsCount];
	pthread_create(&tid[0], NULL, producentA, NULL);
	pthread_create(&tid[1], NULL, producentB, NULL);
	pthread_create(&tid[2], NULL, konsument, (void*)0L);
	pthread_create(&tid[3], NULL, konsument, (void*)1L);

	sleep(sekundy);

	// Wejscie do sekcji krytycznej "zamraza" pozostale watki (dzialaja w
	// nieskonczonych petlach) - mozna bezpiecznie odczytac stan i zakonczyc.
	mutex.p();

	long pobraneRazem = pobrane[0] + pobrane[1];
	long wyprodukowane = wyprodukowaneA + wyprodukowaneB;
	if (wyprodukowane - pobraneRazem != count)
		blad("bilans: wyprodukowane - pobrane != count");

	std::cout << "\n===== PODSUMOWANIE =====\n"
	          << "Wyprodukowane: A=" << wyprodukowaneA << "  B=" << wyprodukowaneB << "\n"
	          << "Pobrane:      K1=" << pobrane[0] << "  K2=" << pobrane[1] << "\n"
	          << "Stan koncowy: count=" << count << "\n"
	          << "count przy zapisie A:";
	for (int i = 0; i <= N; ++i)
		if (histA[i]) std::cout << "  " << i << ":" << histA[i];
	std::cout << "\ncount przy zapisie B:";
	for (int i = 0; i <= N; ++i)
		if (histB[i]) std::cout << "  " << i << ":" << histB[i];
	std::cout << "\nNajdluzsze oczekiwanie [ms]: A=" << maxCzekanie[0]
	          << "  B=" << maxCzekanie[1] << "  K=" << maxCzekanie[2] << "\n";

	bool postep = wyprodukowaneA > 0 && wyprodukowaneB > 0 && pobrane[0] > 0 && pobrane[1] > 0;
	if (!postep)
		std::cout << "!!! UWAGA: ktorys watek nie wykonal zadnej operacji (zaglodzenie?)\n";

	bool ok = bledy == 0 && postep;
	std::cout << (ok ? "WYNIK: OK" : "WYNIK: BLEDY") << " (bledow: " << bledy << ")\n";
	std::cout.flush();

	// _exit zamiast return: pozostale watki sa zablokowane na semaforach,
	// nie wolamy destruktorow obiektow globalnych.
	_exit(ok ? 0 : 1);
}
