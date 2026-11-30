# L2-TASK1: Protecting Shared State with a Mutex

## Build & Run Modes

- **Unprotected loop (`CONFIG_USE_MUTEX=n`):**
  ```bash
  west build -d build -p always -b native_sim app -- -DCONFIG_USE_MUTEX=n
  ./build/zephyr/zephyr.exe
  ```
- **Mutex-protected loop (`CONFIG_USE_MUTEX=y`, default):**
  ```bash
  west build -d build -p always -b native_sim app -- -DCONFIG_USE_MUTEX=y
  ./build/zephyr/zephyr.exe
  ```

## Measured Results

### Unprotected Run (`CONFIG_USE_MUTEX=n`)
```text

```

### Mutex-Protected Run (`CONFIG_USE_MUTEX=y`)
```text

```

## Explanation

1. **Why the unprotected read-modify-write loses increments:**
   Each worker executes three separate steps: read `shared_counter` into `temp`, pause inside `k_busy_wait(1)`, and write `temp + 1` back to `shared_counter`. Because the two equal-priority threads (priority 5) run concurrently without synchronization, Thread B can read `shared_counter` while Thread A is still inside `k_busy_wait(1)` before writing its update. Both threads compute `temp + 1` from the same stale value, causing the second write to overwrite the first and losing increments.
2. **How and why the final counter values differ:**
   In the unprotected run, lost updates reduce the final counter well below the expected `2000` (each overlapping read-modify-write drops one increment). In the mutex-protected run, `k_mutex_lock(&counter_mutex, K_FOREVER)` serializes access to the critical section so no thread can read `shared_counter` until the previous thread finishes writing `temp + 1`, always producing the exact expected total of `2000`.
