#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(sync_mutex, LOG_LEVEL_INF);

#define STACK_SIZE 1024
#define ITERATIONS 1000

static volatile int shared_counter = 0;
#if defined(CONFIG_USE_MUTEX)
K_MUTEX_DEFINE(counter_mutex);
#endif

/*
 * Why unprotected read-modify-write loses increments (CONFIG_USE_MUTEX=n):
 * Reading shared_counter into a local variable (temp), busy-waiting, and
 * writing (temp + 1) back is not atomic. Both equal-priority threads can
 * load the same value of shared_counter before either writes back, so the
 * second write overwrites the first and one increment is permanently lost.
 *
 * With CONFIG_USE_MUTEX=y, counter_mutex enforces mutual exclusion across
 * the entire read-modify-write sequence, guaranteeing all 2000 increments.
 */
void worker_fn(void *p1, void *p2, void *p3)
{
	const char *name = (const char *)p1;

	for (int i = 0; i < ITERATIONS; i++) {
#if defined(CONFIG_USE_MUTEX)
		k_mutex_lock(&counter_mutex, K_FOREVER);
#endif
		int temp = shared_counter;
		k_busy_wait(1);
		shared_counter = temp + 1;
#if defined(CONFIG_USE_MUTEX)
		k_mutex_unlock(&counter_mutex);
#endif
	}

	LOG_INF("%s finished (current counter = %d)", name, shared_counter);
}

K_THREAD_DEFINE(thread_a, STACK_SIZE, worker_fn, "Thread A", NULL, NULL, 5, 0, 0);
K_THREAD_DEFINE(thread_b, STACK_SIZE, worker_fn, "Thread B", NULL, NULL, 5, 0, 0);

int main(void)
{
	k_thread_join(thread_a, K_FOREVER);
	k_thread_join(thread_b, K_FOREVER);

#if defined(CONFIG_USE_MUTEX)
	LOG_INF("Expected: %d | Actual (MUTEX PROTECTED): %d",
		ITERATIONS * 2, shared_counter);
#else
	LOG_INF("Expected: %d | Actual (UNPROTECTED): %d",
		ITERATIONS * 2, shared_counter);
#endif
	return 0;
}
