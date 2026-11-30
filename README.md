# L6-TASK1: Latency Investigation and CTF Tracing

## 1. Latency Output Comparison (Same Workload: 45 ms Maintenance Load, 250 ms Period, 10 ms Deadline)

### Original Run (`CONTROL_PRIORITY = 7`, `MAINTENANCE_PRIORITY = 4`)
```text
uart connected to pseudotty: /dev/pts/4
*** Booting Zephyr OS build v4.2.0 ***
[00:00:00.000,000] [0m<inf> homework: === L6 Homework: Runtime Investigation ===[0m
[00:00:00.000,000] [0m<inf> homework: Control work must start within 10 ms[0m
[00:00:00.000,000] [0m<inf> homework: Inspect, measure, trace, explain, and correct the delay[0m
[00:00:00.545,000] [1;33m<wrn> homework: [CONTROL] DEADLINE MISS seq=0 latency=40 ms (limit=10 ms, total_misses=1, suppressed=0)[0m
[00:00:01.545,000] [1;33m<wrn> homework: [CONTROL] DEADLINE MISS seq=4 latency=40 ms (limit=10 ms, total_misses=5, suppressed=3)[0m

Stopped at 2.200s
```

### Corrected Run (`CONTROL_PRIORITY = 3`, `MAINTENANCE_PRIORITY = 7`)
```text
uart connected to pseudotty: /dev/pts/4
*** Booting Zephyr OS build v4.2.0 ***
[00:00:00.000,000] [0m<inf> homework: === L6 Homework: Runtime Investigation ===[0m
[00:00:00.000,000] [0m<inf> homework: Control work must start within 10 ms[0m
[00:00:00.000,000] [0m<inf> homework: Inspect, measure, trace, explain, and correct the delay[0m
[00:00:00.500,000] [0m<inf> homework: [CONTROL] processed seq=0 latency=0 ms (misses=0)[0m
[00:00:00.750,000] [0m<inf> homework: [CONTROL] processed seq=1 latency=0 ms (misses=0)[0m
[00:00:01.000,000] [0m<inf> homework: [CONTROL] processed seq=2 latency=0 ms (misses=0)[0m
[00:00:01.250,000] [0m<inf> homework: [CONTROL] processed seq=3 latency=0 ms (misses=0)[0m
[00:00:01.500,000] [0m<inf> homework: [CONTROL] processed seq=4 latency=0 ms (misses=0)[0m

Stopped at 2.200s
```

## 2. Kernel Shell Output (`kernel thread list`)

### Original Thread Priorities and States
```text
*** Booting Zephyr OS build v4.2.0 ***
[00:00:00.000,000] <inf> homework: === L6 Homework: Runtime Investigation ===
[00:00:00.000,000] <inf> homework: Control work must start within 10 ms
[00:00:00.000,000] <inf> homework: Inspect, measure, trace, explain, and correct the delay

uart:~$ 
uart:~$ kernel thread list
Scheduler: 0 since last call
Threads:
 0x80626c0 maintenance
	options: 0x0, priority: 4 timeout: 0
	state: pending, entry: 0x80495f4
	stack size 2048, unused 2024, usage 24 / 2048 (1 %)

 0x8062760 control   
	options: 0x0, priority: 7 timeout: 0
	state: pending, entry: 0x804961a
	stack size 2048, unused 2024, usage 24 / 2048 (1 %)

*0x80630e0 shell_uart
	options: 0x0, priority: 14 timeout: 0
	state: queued, entry: 0x804f9d0
	stack size 2048, unused 2024, usage 24 / 2048 (1 %)

 0x8063a20 sysworkq  
	options: 0x1, priority: -1 timeout: 0
	state: pending, entry: 0x8055223
	stack size 1024, unused 1000, usage 24 / 1024 (2 %)

 0x8062800 logging   
	options: 0x0, priority: 14 timeout: 0
	state: pending, entry: 0x804bb67
	stack size 768, unused 744, usage 24 / 768 (3 %)

 0x80637e0 idle      
	options: 0x1, priority: 15 timeout: 0
	state: , entry: 0x8052edb
	stack size 256, unused 232, usage 24 / 256 (9 %)

uart:~$ 
Stopped at 1.100s
```

### Corrected Thread Priorities and States
```text
*** Booting Zephyr OS build v4.2.0 ***
[00:00:00.000,000] <inf> homework: === L6 Homework: Runtime Investigation ===
[00:00:00.000,000] <inf> homework: Control work must start within 10 ms
[00:00:00.000,000] <inf> homework: Inspect, measure, trace, explain, and correct the delay

uart:~$ 
uart:~$ kernel thread list
Scheduler: 0 since last call
Threads:
 0x80626c0 maintenance
	options: 0x0, priority: 7 timeout: 0
	state: pending, entry: 0x80495f4
	stack size 2048, unused 2024, usage 24 / 2048 (1 %)

 0x8062760 control   
	options: 0x0, priority: 3 timeout: 0
	state: pending, entry: 0x804961a
	stack size 2048, unused 2024, usage 24 / 2048 (1 %)

*0x80630e0 shell_uart
	options: 0x0, priority: 14 timeout: 0
	state: queued, entry: 0x804f9d0
	stack size 2048, unused 2024, usage 24 / 2048 (1 %)

 0x8063a20 sysworkq  
	options: 0x1, priority: -1 timeout: 0
	state: pending, entry: 0x8055223
	stack size 1024, unused 1000, usage 24 / 1024 (2 %)

 0x8062800 logging   
	options: 0x0, priority: 14 timeout: 0
	state: pending, entry: 0x804bb67
	stack size 768, unused 744, usage 24 / 768 (3 %)

 0x80637e0 idle      
	options: 0x1, priority: 15 timeout: 0
	state: , entry: 0x8052edb
	stack size 256, unused 232, usage 24 / 256 (9 %)

uart:~$ 
Stopped at 1.100s
```

## 3. Decoded CTF Scheduler Trace (`babeltrace2`)

Full decoded trace saved in [`traces/l6-ctf-trace.txt`](traces/l6-ctf-trace.txt). Key scheduler transitions around `ctrl_ready` and `ctrl_start` in the original failing run:

```text
[00:00:00.000000000] (+0.000000000) thread_switched_out: { thread_id = 134625408, name = "main" }
[00:00:00.000000000] (+0.000000000) thread_switched_in: { thread_id = 134620864, name = "maintenance" }
[00:00:00.000000000] (+0.000000000) thread_switched_out: { thread_id = 134620864, name = "maintenance" }
[00:00:00.000000000] (+0.000000000) thread_switched_in: { thread_id = 134621024, name = "control" }
[00:00:00.000000000] (+0.000000000) thread_switched_out: { thread_id = 134621024, name = "control" }
[00:00:00.000000000] (+0.000000000) thread_switched_in: { thread_id = 134621184, name = "logging" }
[00:00:00.000000000] (+0.000000000) thread_switched_out: { thread_id = 134621184, name = "logging" }
[00:00:00.000000000] (+0.000000000) thread_switched_in: { thread_id = 134623456, name = "shell_uart" }
[00:00:00.000000000] (+0.000000000) thread_switched_out: { thread_id = 134623456, name = "shell_uart" }
[00:00:00.000000000] (+0.000000000) thread_switched_in: { thread_id = 134625248, name = "idle" }
[00:00:00.000000000] (+0.000000000) thread_switched_out: { thread_id = 134625408, name = "main" }
[00:00:00.000000000] (+0.000000000) thread_switched_in: { thread_id = 134620864, name = "maintenance" }
[00:00:00.000000000] (+0.000000000) thread_switched_out: { thread_id = 134620864, name = "maintenance" }
[00:00:00.000000000] (+0.000000000) thread_switched_in: { thread_id = 134621024, name = "control" }
[00:00:00.000000000] (+0.000000000) thread_switched_out: { thread_id = 134621024, name = "control" }
[00:00:00.000000000] (+0.000000000) thread_switched_in: { thread_id = 134621184, name = "logging" }
[00:00:00.000000000] (+0.000000000) thread_switched_out: { thread_id = 134621184, name = "logging" }
[00:00:00.000000000] (+0.000000000) thread_switched_in: { thread_id = 134623456, name = "shell_uart" }
[00:00:00.000000000] (+0.000000000) thread_switched_out: { thread_id = 134623456, name = "shell_uart" }
[00:00:00.000000000] (+0.000000000) thread_switched_in: { thread_id = 134625248, name = "idle" }
[00:00:00.500000000] (+0.000000000) named_event: { name = "ctrl_ready", arg0 = 0, arg1 = 500 }
[00:00:00.500000000] (+0.000000000) thread_switched_out: { thread_id = 134625248, name = "idle" }
[00:00:00.500000000] (+0.000000000) thread_switched_in: { thread_id = 134620864, name = "maintenance" }
[00:00:00.500000000] (+0.000000000) named_event: { name = "ctrl_ready", arg0 = 0, arg1 = 500 }
[00:00:00.500000000] (+0.000000000) thread_switched_out: { thread_id = 134625248, name = "idle" }
[00:00:00.500000000] (+0.000000000) thread_switched_in: { thread_id = 134620864, name = "maintenance" }
[00:00:00.545000000] (+0.000000000) thread_switched_out: { thread_id = 134620864, name = "maintenance" }
[00:00:00.545000000] (+0.000000000) thread_switched_in: { thread_id = 134621024, name = "control" }
[00:00:00.545000000] (+0.000000000) named_event: { name = "ctrl_start", arg0 = 0, arg1 = 40 }
[00:00:00.545000000] (+0.000000000) thread_switched_out: { thread_id = 134621024, name = "control" }
[00:00:00.545000000] (+0.000000000) thread_switched_in: { thread_id = 134625248, name = "idle" }
[00:00:00.545000000] (+0.000000000) thread_switched_out: { thread_id = 134620864, name = "maintenance" }
[00:00:00.545000000] (+0.000000000) thread_switched_in: { thread_id = 134621024, name = "control" }
[00:00:00.545000000] (+0.000000000) named_event: { name = "ctrl_start", arg0 = 0, arg1 = 40 }
[00:00:00.545000000] (+0.000000000) thread_switched_out: { thread_id = 134621024, name = "control" }
[00:00:00.545000000] (+0.000000000) thread_switched_in: { thread_id = 134625248, name = "idle" }
[00:00:00.700000000] (+0.000000000) thread_switched_out: { thread_id = 134625248, name = "idle" }
[00:00:00.700000000] (+0.000000000) thread_switched_in: { thread_id = 134623456, name = "shell_uart" }
[00:00:00.700000000] (+0.000000000) thread_switched_out: { thread_id = 134623456, name = "shell_uart" }
[00:00:00.700000000] (+0.000000000) thread_switched_in: { thread_id = 134625248, name = "idle" }
[00:00:00.750000000] (+0.000000000) named_event: { name = "ctrl_ready", arg0 = 1, arg1 = 750 }
[00:00:00.750000000] (+0.000000000) thread_switched_out: { thread_id = 134625248, name = "idle" }
[00:00:00.750000000] (+0.000000000) thread_switched_in: { thread_id = 134620864, name = "maintenance" }
[00:00:00.750000000] (+0.000000000) named_event: { name = "ctrl_ready", arg0 = 1, arg1 = 750 }
[00:00:00.750000000] (+0.000000000) thread_switched_out: { thread_id = 134625248, name = "idle" }
```

## 4. Root-Cause Analysis and Justification

- **Measured Quantity (Start Latency):** Start latency is the elapsed time from when `event_timer_expiry()` posts the control event and emits `ctrl_ready` until `control_fn()` wakes from `k_msgq_get()` and emits `ctrl_start` (`start_ms - event.ready_ms`), bounded by a `10 ms` deadline.
- **Root Cause of the Delay:** In Zephyr, numerically lower preemptive priority values have higher scheduling precedence. In the original configuration, `maintenance` ran at priority `4` while `control` ran at priority `7`. Because `event_timer_expiry()` released both `control_queue` and `maintenance_start` simultaneously every `250 ms`, the scheduler dispatched `maintenance` first, blocking `control` for the entire `45 ms` `k_busy_wait(45000)` duration and causing `40 ms` start latencies (100% deadline misses).
- **Justification for Priority Change:** Raising `CONTROL_PRIORITY` to `3` and lowering `MAINTENANCE_PRIORITY` to `7` aligns scheduling precedence with real-time urgency. When both threads become ready on timer expiry, `control` immediately preempts `maintenance`, reducing start latency from `40 ms` to `0 ms` (`0` deadline misses) while `maintenance` still completes its `45 ms` background work within the remaining `250 ms` period.
