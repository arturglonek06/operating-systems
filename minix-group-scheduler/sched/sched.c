/* Zadanie 2 - program testowy szeregowania A/B/C.
 *
 *   sched q TA TB TC   - ustawia kwanty kategorii A, B, C i konczy
 *   sched A|B|C        - ustawia sobie kategorie i liczy w nieskonczonej
 *                        petli (nic nie wypisuje; obserwacja przez ps)
 */
#include <lib.h>
#include <stdlib.h>
#include <unistd.h>

#define SCHEDCTL_NR 79		/* = SCHEDCTL z <minix/callnr.h> */

int schedctl(int op, int a, int b)
{
	message m;
	m.m1_i1 = op;
	m.m1_i2 = a;
	m.m1_i3 = b;
	return _syscall(MM, SCHEDCTL_NR, &m);
}

int main(int argc, char *argv[])
{
	volatile unsigned long x = 0;
	int g;

	if (argc == 5 && argv[1][0] == 'q') {
		if (schedctl(2, 0, atoi(argv[2])) < 0) return 1;
		if (schedctl(2, 1, atoi(argv[3])) < 0) return 1;
		if (schedctl(2, 2, atoi(argv[4])) < 0) return 1;
		return 0;
	}
	if (argc != 2) return 2;

	switch (argv[1][0]) {
	case 'A': case 'a': g = 0; break;
	case 'B': case 'b': g = 1; break;
	case 'C': case 'c': g = 2; break;
	default: return 2;
	}
	if (schedctl(1, 0, g) < 0) return 1;	/* pid 0 = ja */

	for (;;) x++;
}
