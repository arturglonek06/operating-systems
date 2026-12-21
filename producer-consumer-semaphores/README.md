# Producers & Consumers with Semaphores (Operating Systems)

A solution to a synchronisation problem with asymmetric conditions, written in C++ with POSIX threads and **semaphores only** (`p`/`v` operations).

## Problem

- A 9‑element FIFO buffer shared by two producers and two consumers.
- Producer **A** writes `A` and may write only while the buffer holds **fewer than 5** elements.
- Producer **B** writes `B` and may write only while the buffer holds **more than 3** elements.

Ordinary counting semaphores (`full`/`empty`) are not enough here. Both producers' conditions are thresholds on the same shared counter, and each of B's writes changes whether A may write.

## Solution: passing the baton

- A `mutex` guards the critical section. Each process type has its own private semaphore (`semA`, `semB`, `semK`, all starting at 0) and a counter of waiting processes.
- A process that cannot proceed increments its waiting counter before releasing `mutex`, so no wake‑up is lost, and then sleeps on its private semaphore.
- When a process finishes an operation, it calls `wake()`. That function hands the critical section **directly** to one waiting process that may now proceed. If no such process exists, it releases `mutex`.
- Anti‑starvation rules:
  - A has priority, and B does not write while A is waiting.
  - Consumers do not take elements while B is waiting with `count ≤ 3`, so the buffer can only grow until B gets its turn.

The Polish [`README.pl.md`](README.pl.md) argues correctness in full: mutual exclusion, the task's conditions, freedom from deadlock and freedom from starvation.

## Testing

`make test` runs 6 scenarios with different production and consumption delays. While the program runs, it checks inside the critical section:
- that A and B write only when their conditions hold, and that no one takes from an empty buffer;
- FIFO order and the balance `produced − consumed = count`;
- that all 4 threads make progress, and it reports the longest wait for each process type.

All scenarios passed on Linux (gcc 14) on aarch64 and x86_64, with 1 and 2 cores. A **ThreadSanitizer** run found no data races.

```bash
make
./zadanie4 [seconds] [delay_A_ms] [delay_B_ms] [delay_consumer_ms] [-v]
make test
```

`semaphore.h` (a thin wrapper over POSIX `sem_t`) was provided with the course.
