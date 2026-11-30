# L3-TASK1: Event-Driven Workqueue

## Shared State Protection (`atomic_t`)

`queued_events` is incremented by the sensor producer thread (`sensor_sim_id`, priority 4) and read/cleared by `sensor_work_handler()` on the system workqueue thread. Defining `queued_events` as `atomic_t` and clearing it with `atomic_set(&queued_events, 0)` performs an atomic read-and-reset, eliminating the race window where a higher-priority sensor event arriving between reading `queued_events` and setting it to `0` would be overwritten and lost.

## Wake-Up Comparison: 10 ms Polling Loop vs. Event-Driven Workqueue

| Metric (over 1,000 ms / 10 sensor periods of 100 ms) | Original 10 ms Polling Loop | Event-Driven Delayable Workqueue |
| :--- | :--- | :--- |
| **Wake-ups per 100 ms sensor period** | 10 wake-ups (1 every 10 ms) | 1 work handler execution per debounced event |
| **Unnecessary (empty) wake-ups per 100 ms** | **9 unnecessary wake-ups** (90% idle wake-ups) | **0 unnecessary wake-ups** |
| **Wake-ups over 1,000 ms (10 periods)** | 100 total wake-ups (90 unnecessary) | 10 handler executions (and 5-event bursts coalesce into 1 run) |

### Measured Output (`native_sim`, ~1.1 s window)
```text
*** Booting Zephyr OS build v4.2.0 ***
[00:00:00.110,000] [0m<inf> deferred_work: Simulating burst of 5 events within ~8 ms (< 20 ms debounce)[0m
[00:00:00.140,000] [0m<inf> deferred_work: WORK handler run #1 (debounced 5 event(s), total_events=5)[0m
[00:00:00.260,000] [0m<inf> deferred_work: WORK handler run #2 (debounced 1 event(s), total_events=6)[0m
[00:00:00.370,000] [0m<inf> deferred_work: WORK handler run #3 (debounced 1 event(s), total_events=7)[0m
[00:00:00.480,000] [0m<inf> deferred_work: WORK handler run #4 (debounced 1 event(s), total_events=8)[0m
[00:00:00.590,000] [0m<inf> deferred_work: WORK handler run #5 (debounced 1 event(s), total_events=9)[0m
[00:00:00.700,000] [0m<inf> deferred_work: WORK handler run #6 (debounced 1 event(s), total_events=10)[0m
[00:00:00.810,000] [0m<inf> deferred_work: WORK handler run #7 (debounced 1 event(s), total_events=11)[0m
[00:00:00.920,000] [0m<inf> deferred_work: WORK handler run #8 (debounced 1 event(s), total_events=12)[0m
[00:00:01.030,000] [0m<inf> deferred_work: WORK handler run #9 (debounced 1 event(s), total_events=13)[0m

Stopped at 1.110s
```
