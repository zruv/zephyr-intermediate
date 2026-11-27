#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/zbus/zbus.h>

LOG_MODULE_REGISTER(zbus_sensor, LOG_LEVEL_INF);

#define STACK_SIZE 1024

struct sensor_sample {
	uint32_t seq;
	int32_t temp_c;
	int32_t humidity;
};

/* 1. Fast synchronous listener for immediate display updates */
static void display_listener_cb(const struct zbus_channel *chan)
{
	const struct sensor_sample *sample = zbus_chan_const_msg(chan);

	LOG_INF("[DISPLAY - Fast Listener] seq=%u | Temp=%d C | Hum=%d%%",
		sample->seq, sample->temp_c, sample->humidity);
}

ZBUS_LISTENER_DEFINE(display_lis, display_listener_cb);

/* 2. Asynchronous subscriber for decoupled background logging */
ZBUS_SUBSCRIBER_DEFINE(logger_sub, 8);

/* 3. Zbus channel connecting publisher, listener, and subscriber */
ZBUS_CHAN_DEFINE(sensor_chan,
		 struct sensor_sample,
		 NULL,
		 NULL,
		 ZBUS_OBSERVERS(display_lis, logger_sub),
		 ZBUS_MSG_INIT(.seq = 0, .temp_c = 25, .humidity = 50));

/* Publisher thread: publishes simulated samples every 100 ms */
void publisher_fn(void *p1, void *p2, void *p3)
{
	struct sensor_sample sample = {
		.seq = 0,
		.temp_c = 24,
		.humidity = 48,
	};

	while (1) {
		sample.seq++;
		sample.temp_c = 24 + (sample.seq % 6);
		sample.humidity = 48 + (sample.seq % 10);

		zbus_chan_pub(&sensor_chan, &sample, K_MSEC(100));
		k_sleep(K_MSEC(100));
	}
}

/* Slower subscriber thread: decouples logging from the fast publish path */
void logger_fn(void *p1, void *p2, void *p3)
{
	const struct zbus_channel *chan;
	struct sensor_sample copy;

	while (1) {
		if (zbus_sub_wait(&logger_sub, &chan, K_FOREVER) == 0) {
			if (chan == &sensor_chan) {
				/* Simulate slower logging latency without blocking publisher */
				k_sleep(K_MSEC(40));
				zbus_chan_read(&sensor_chan, &copy, K_MSEC(50));
				LOG_INF("[LOGGER  - Slow Subscriber] Logged seq=%u | Temp=%d C | Hum=%d%%",
					copy.seq, copy.temp_c, copy.humidity);
			}
		}
	}
}

K_THREAD_DEFINE(publisher_id, STACK_SIZE, publisher_fn, NULL, NULL, NULL, 4, 0, 0);
K_THREAD_DEFINE(logger_id, STACK_SIZE, logger_fn, NULL, NULL, NULL, 5, 0, 0);
