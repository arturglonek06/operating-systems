#include <stdio.h>
#include <stdlib.h>
#include <lib.h>
#include <errno.h>

int getprocnr(int pid)
{
    message m;
    m.m1_i1 = pid;
    return _syscall(MM, GETPROCNR, &m);
}
int main(int argc, char *argv[])
{
    int start_pid, current_pid, result, i;
    start_pid = atoi(argv[1]);
    printf("Sprawdzanie pozycji w tablicy dla procesow %d - %d:\n", start_pid, start_pid + 10);

    for (i = 0; i <= 10; i++) {
        current_pid = start_pid + i;
        result = getprocnr(current_pid);

        if (result == -1) {
            printf("PID: %5d | Blad, kod (errno): %d\n", current_pid, errno);
        } else {
            printf("PID: %5d | Indeks w tablicy: %d\n", current_pid, result);
        }
    }

    return 0;
}
