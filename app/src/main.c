#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(deferred_work, LOG_LEVEL_INF);

#define STACK_SIZE 1024
#define DEBOUNCE_MS 20

K_SEM_DEFINE(sensor_sem, 0, 1);

static uint32_t queued_events = 0;
static uint32_t handler_runs = 0;

static void sensor_work_handler(struct k_work *work)
{
	struct k_work_delayable *dwork = k_work_delayable_from_work(work);

	ARG_UNUSED(dwork);
	handler_runs++;
	LOG_INF("WORK handler run #%u (debounced %u event(s))",
		handler_runs, queued_events);
	queued_events = 0;
}

K_WORK_DELAYABLE_DEFINE(sensor_dwork, sensor_work_handler);

static void simulate_burst_5_events(void)
{
	for (int i = 0; i < 5; i++) {
		queued_events++;
		k_sem_give(&sensor_sem);
		k_work_reschedule(&sensor_dwork, K_MSEC(DEBOUNCE_MS));
		k_busy_wait(2000);
	}
}

void sensor_sim_fn(void *p1, void *p2, void *p3)
{
	bool first_cycle = true;

	while (1) {
		k_sleep(K_MSEC(100));

		if (first_cycle) {
			first_cycle = false;
			LOG_INF("Simulating burst of 5 events within ~8 ms (< %d ms debounce)",
				DEBOUNCE_MS);
			simulate_burst_5_events();
		} else {
			queued_events++;
			k_sem_give(&sensor_sem);
			k_work_reschedule(&sensor_dwork, K_MSEC(DEBOUNCE_MS));
		}
	}
}

void event_dispatcher_fn(void *p1, void *p2, void *p3)
{
	while (1) {
		k_sem_take(&sensor_sem, K_FOREVER);
	}
}

K_THREAD_DEFINE(sensor_sim_id, STACK_SIZE, sensor_sim_fn, NULL, NULL, NULL, 4, 0, 0);
K_THREAD_DEFINE(dispatcher_id, STACK_SIZE, event_dispatcher_fn, NULL, NULL, NULL, 5, 0, 0);
