# Operating Systems: MINIX Kernel & Concurrency

My assignments for *Operating Systems (SOI)* at Warsaw University of Technology, semester 3. They cover changes to the **MINIX 2** kernel and classic synchronisation problems in **C++ with POSIX threads**.

| Project | Area | Summary |
|---|---|---|
| [`minix-getprocnr-syscall`](minix-getprocnr-syscall) | Kernel / system calls | A new MINIX system call, `GETPROCNR`, that returns a process's slot in the memory manager's process table. A user‑space test is included. |
| [`minix-group-scheduler`](minix-group-scheduler) | Kernel / scheduling | A change to the MINIX scheduler: Round‑Robin with process groups A, B and C, each with its own time quantum. A new `SCHEDCTL` system call configures it, and a test script shows how CPU time is shared. |
| [`producer-consumer-semaphores`](producer-consumer-semaphores) | Synchronisation | Producers and consumers with asymmetric buffer conditions, solved with semaphores only (*passing the baton*). Includes correctness arguments covering deadlock and starvation, automated checks, 6 stress scenarios and a ThreadSanitizer run. |
| [`producer-consumer-monitor`](producer-consumer-monitor) | Synchronisation | The same problem solved with a monitor and condition variables |

Each folder has its own README. The detailed reports and comments are in Polish.

## Building

- **MINIX projects:** copy the changed files over a MINIX 2 source tree, then rebuild the kernel and servers (`make hdboot` in `/usr/src/tools`) and reboot. Compile the test programs inside MINIX with `cc`.
- **Concurrency projects (Linux):** run `make` in the folder; `make test` runs the scenarios for the semaphore version.

The course provided `semaphore.h` and `monitor.h` (thin wrappers over POSIX semaphores).
