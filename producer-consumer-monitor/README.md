# Producers & Consumers with a Monitor (Operating Systems)

The same problem as [`producer-consumer-semaphores`](../producer-consumer-semaphores): a 9‑element FIFO buffer, producer A may write only while the buffer holds fewer than 5 elements, and producer B only while it holds more than 3. This time it is solved with a **monitor** and **condition variables**.

- The buffer and its counters form a monitor class (`Buffer : private Monitor`).
- A thread that cannot proceed increments its waiting counter and calls `wait` on its condition, which releases the monitor.
- A thread that finishes an operation calls `wakeNext()`. This signals one waiting thread that may now proceed, handing the monitor directly to it.

```bash
make
./zadanie4 [seconds] [delay_A_ms] [delay_B_ms] [delay_C_ms]
```

The report (in Polish) is in `Raport4_soi_monitor.pdf`. `monitor.h` (a Monitor and Condition implementation on top of POSIX semaphores) was provided with the course.
