#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/task_wdt/task_wdt.h>

LOG_MODULE_REGISTER(reliability_lab, LOG_LEVEL_INF);

#define STACK_SIZE       1024
#define QUEUE_CAPACITY   8
#define WARN_THRESHOLD   ((QUEUE_CAPACITY * 75) / 100) /* 6 items = 75% */
#define WDT_TIMEOUT_MS   500

struct sensor_sample {
	uint32_t seq;
	int32_t value;
};

K_MSGQ_DEFINE(sensor_msgq, sizeof(struct sensor_sample), QUEUE_CAPACITY, 4);

static int consumer_wdt_id = -1;

static void consumer_wdt_callback(int channel_id, void *user_data)
{
	LOG_ERR("[WATCHDOG CALLBACK] Consumer thread stuck! Channel %d timed out (queue=%u/%u)",
		channel_id, k_msgq_num_used_get(&sensor_msgq), QUEUE_CAPACITY);
}

/* Producer thread: pushes simulated samples every 100 ms */
void producer_fn(void *p1, void *p2, void *p3)
{
	struct sensor_sample sample = { .seq = 0, .value = 100 };

	while (1) {
		sample.seq++;
		sample.value = 100 + (sample.seq % 50);

		int ret = k_msgq_put(&sensor_msgq, &sample, K_NO_WAIT);
		if (ret == 0) {
			LOG_INF("[PRODUCER] Enqueued seq=%u (used=%u/%u)",
				sample.seq, k_msgq_num_used_get(&sensor_msgq), QUEUE_CAPACITY);
		} else {
			LOG_ERR("[PRODUCER] Queue FULL (%u/%u)! Dropped seq=%u (err=%d)",
				k_msgq_num_used_get(&sensor_msgq), QUEUE_CAPACITY, sample.seq, ret);
		}

		k_sleep(K_MSEC(100));
	}
}

/* Consumer thread: processes 3 items, then simulates a stuck stall */
void consumer_fn(void *p1, void *p2, void *p3)
{
	struct sensor_sample item;
	uint32_t processed = 0;

	consumer_wdt_id = task_wdt_add(WDT_TIMEOUT_MS, consumer_wdt_callback, NULL);
	if (consumer_wdt_id < 0) {
		LOG_ERR("Failed to register task watchdog (%d)", consumer_wdt_id);
		return;
	}

	while (1) {
		if (k_msgq_get(&sensor_msgq, &item, K_MSEC(200)) == 0) {
			processed++;
			LOG_INF("[CONSUMER] Processed seq=%u (val=%d)", item.seq, item.value);
			task_wdt_feed(consumer_wdt_id);

			if (processed == 3) {
				LOG_WRN("[CONSUMER] Simulating stuck consumer (sleeping 1500 ms)...");
				k_sleep(K_MSEC(1500));
				LOG_INF("[CONSUMER] Recovered from stall, feeding watchdog");
				task_wdt_feed(consumer_wdt_id);
			}
		} else {
			task_wdt_feed(consumer_wdt_id);
		}
	}
}

/* Health-check thread: monitors queue fill level and warns at >= 75% capacity */
void health_monitor_fn(void *p1, void *p2, void *p3)
{
	while (1) {
		uint32_t used = k_msgq_num_used_get(&sensor_msgq);
		uint32_t pct = (used * 100U) / QUEUE_CAPACITY;

		if (used >= WARN_THRESHOLD) {
			LOG_WRN("[HEALTH CHECK] Queue fill high: %u/%u (%u%% >= 75%% threshold)",
				used, QUEUE_CAPACITY, pct);
		}

		k_sleep(K_MSEC(100));
	}
}

int main(void)
{
	int ret = task_wdt_init(NULL);
	if (ret < 0) {
		LOG_ERR("task_wdt_init failed (%d)", ret);
	}
	return 0;
}

K_THREAD_DEFINE(producer_id, STACK_SIZE, producer_fn, NULL, NULL, NULL, 4, 0, 100);
K_THREAD_DEFINE(consumer_id, STACK_SIZE, consumer_fn, NULL, NULL, NULL, 5, 0, 100);
K_THREAD_DEFINE(health_id, STACK_SIZE, health_monitor_fn, NULL, NULL, NULL, 3, 0, 100);
