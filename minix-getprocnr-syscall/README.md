# MINIX: adding a system call (`GETPROCNR`)

A new system call added to the **MINIX 2** memory manager (MM). It returns the index of a process in the MM process table for a given PID, or `ENOENT` if no live process has that PID.

- `include/minix/callnr.h`: registers call number 78 and raises `NCALLS`.
- `src/mm/table.c`, `src/fs/table.c`: entries in the MM and FS call tables.
- `src/mm/misc.c`, `src/mm/proto.h`: `do_getprocnr()` scans `mproc[]` for an in‑use slot with a matching PID.
- `test.c`: a user‑space test that calls `_syscall(MM, GETPROCNR, …)` for a range of 11 PIDs and prints each index or `errno`.

Only the changed files of the MINIX source tree are included here.
