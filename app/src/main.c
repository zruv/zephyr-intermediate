#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/tracing/tracing.h>

LOG_MODULE_REGISTER(homework, LOG_LEVEL_INF);

#define STACK_SIZE            2048
#define CONTROL_PRIORITY         3
#define MAINTENANCE_PRIORITY     7
#define EVENT_PERIOD_MS        250
#define MAINTENANCE_LOAD_US  45000
#define CONTROL_DEADLINE_MS     10
#define WARN_RATELIMIT_MS     1000

struct control_event {
	uint32_t seq;
	uint32_t ready_ms;
};

K_MSGQ_DEFINE(control_queue, sizeof(struct control_event), 4, 4);
K_SEM_DEFINE(maintenance_start, 0, 1);

static uint32_t deadline_misses;

/* ================================================================== */
/*  Timer expiry: creates one control event                           */
/* ================================================================== */

static void event_timer_expiry(struct k_timer *timer)
{
	ARG_UNUSED(timer);

	static uint32_t seq;
	struct control_event event = {
		.seq = seq++,
		.ready_ms = k_uptime_get_32(),
	};

	int ret = k_msgq_put(&control_queue, &event, K_NO_WAIT);

	if (ret != 0) {
		return;
	}

	k_sem_give(&maintenance_start);

	sys_trace_named_event("ctrl_ready", event.seq, event.ready_ms);
}

K_TIMER_DEFINE(event_timer, event_timer_expiry, NULL);

/* ================================================================== */
/*  Control thread                                                   */
/* ================================================================== */

static void control_fn(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	static uint32_t last_warn_ms;
	static uint32_t suppressed_warns;

	while (true) {
		struct control_event event;
		int ret = k_msgq_get(&control_queue, &event, K_FOREVER);

		if (ret != 0) {
			LOG_ERR("[CONTROL] receive failed: %d", ret);
			continue;
		}

		uint32_t start_ms = k_uptime_get_32();
		uint32_t latency_ms = start_ms - event.ready_ms;

		sys_trace_named_event("ctrl_start", event.seq, latency_ms);

		if (latency_ms > CONTROL_DEADLINE_MS) {
			deadline_misses++;
			if ((start_ms - last_warn_ms) >= WARN_RATELIMIT_MS || last_warn_ms == 0U) {
				LOG_WRN("[CONTROL] DEADLINE MISS seq=%u latency=%u ms (limit=%u ms, total_misses=%u, suppressed=%u)",
					event.seq, latency_ms, CONTROL_DEADLINE_MS, deadline_misses, suppressed_warns);
				last_warn_ms = start_ms;
				suppressed_warns = 0;
			} else {
				suppressed_warns++;
			}
		} else {
			LOG_INF("[CONTROL] processed seq=%u latency=%u ms (misses=%u)",
				event.seq, latency_ms, deadline_misses);
		}
	}
}

/* ================================================================== */
/*  Background maintenance thread                                    */
/* ================================================================== */

static void maintenance_fn(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	while (true) {
		k_sem_take(&maintenance_start, K_FOREVER);

		/* This work is important, but it has no short deadline. */
		k_busy_wait(MAINTENANCE_LOAD_US);
	}
}

K_THREAD_DEFINE(control, STACK_SIZE, control_fn,
		NULL, NULL, NULL, CONTROL_PRIORITY, 0, 0);

K_THREAD_DEFINE(maintenance, STACK_SIZE, maintenance_fn,
		NULL, NULL, NULL, MAINTENANCE_PRIORITY, 0, 0);

int main(void)
{
	LOG_INF("=== L6 Homework: Runtime Investigation ===");
	LOG_INF("Control work must start within %u ms", CONTROL_DEADLINE_MS);
	LOG_INF("Inspect, measure, trace, explain, and correct the delay");

	k_timer_start(&event_timer, K_MSEC(500), K_MSEC(EVENT_PERIOD_MS));

	return 0;
}
