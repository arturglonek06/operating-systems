# MINIX: Round‑Robin scheduling with process groups A/B/C

A change to the **MINIX 2** kernel scheduler. User processes are split into three groups (A, B and C). Each group has its own time quantum, and processes are rotated Round‑Robin.

- The kernel (`src/kernel/proc.h`, `proc.c`, `glo.h`) gains two per‑process fields, `p_group` and `p_quantum_left`, and a global `group_quantum[]` table. `sched()` lets a process keep the CPU until its group's quantum runs out. Forked children inherit their parent's group (`system.c`).
- A new system call, `SCHEDCTL` (MM call 79, kernel task call `SYS_SCHEDCTL`), sets a process's group or a group's quantum.
- `sched/sched.c` is a test program. `sched q TA TB TC` sets the quanta, and `sched A|B|C` joins a group and runs a CPU‑bound loop.
- `sched/test.sh` starts processes in each group and takes `ps` snapshots to show how CPU time is shared in proportion to the quanta.

Only the changed files of the MINIX source tree are included here.
