/*
 * temp_alarm - Happy-path unit tests
 */

#include <errno.h>
#include <zephyr/fff.h>
#include <zephyr/ztest.h>

#include "sensor_fake.h"
#include "temp_alarm.h"

#define DEFAULT_THRESHOLD 30

static void before(void *fixture)
{
	ARG_UNUSED(fixture);

	sensor_fake_reset();
	sensor_fake_init();

	zassume_ok(temp_alarm_init(&fake_sensor_dev, DEFAULT_THRESHOLD),
		   "precondition: temp_alarm_init must succeed");
}

/* ============================================================================
 * Test Suite: temp_alarm_get_status
 * ============================================================================ */
ZTEST_SUITE(temp_alarm_get_status, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_get_status, test_status_after_init)
{
	struct temp_alarm_status status;

	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");

	zassert_equal(status.last_temp, 0, "last_temp must be 0 after init, got %d",
		      status.last_temp);
	zassert_equal(status.alarm_count, 0U, "alarm_count must be 0 after init, got %u",
		      status.alarm_count);
	zassert_false(status.is_alarming, "is_alarming must be false after init");
	zassert_equal(status.last_error, 0, "last_error must be 0 after init, got %d",
		      status.last_error);
}

/* ============================================================================
 * Test Suite: temp_alarm_check
 * ============================================================================ */
ZTEST_SUITE(temp_alarm_check, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_check, test_below_threshold)
{
	struct temp_alarm_status status;

	sensor_fake_set_temperature(20);
	zassert_ok(temp_alarm_check(), "check must succeed");
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");

	zassert_equal(status.last_temp, 20, "expected last_temp 20, got %d", status.last_temp);
	zassert_false(status.is_alarming, "is_alarming must be false below threshold");
	zassert_equal(fake_sensor_sample_fetch_fake.call_count, 1U,
		      "sample_fetch must be called once");
	zassert_equal(fake_sensor_channel_get_fake.call_count, 1U,
		      "channel_get must be called once");
	zassert_equal(fake_sensor_channel_get_fake.arg1_val, SENSOR_CHAN_AMBIENT_TEMP,
		      "must read SENSOR_CHAN_AMBIENT_TEMP");
}

ZTEST(temp_alarm_check, test_at_threshold)
{
	struct temp_alarm_status status;

	sensor_fake_set_temperature(30);
	zassert_ok(temp_alarm_check(), "check must succeed");
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");

	zassert_false(status.is_alarming, "is_alarming must be false at threshold");
	zassert_equal(status.alarm_count, 0U, "alarm_count must be 0 at threshold");
}

ZTEST(temp_alarm_check, test_above_threshold)
{
	struct temp_alarm_status status;

	sensor_fake_set_temperature(40);
	zassert_ok(temp_alarm_check(), "check must succeed");
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");

	zassert_equal(status.last_temp, 40, "expected last_temp 40, got %d", status.last_temp);
	zassert_true(status.is_alarming, "is_alarming must be true above threshold");
	zassert_equal(status.alarm_count, 1U, "alarm_count must be 1");
}

/* ============================================================================
 * Test Suite: temp_alarm_threshold
 * ============================================================================ */
ZTEST_SUITE(temp_alarm_threshold, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_threshold, test_new_threshold_clears_alarm)
{
	struct temp_alarm_status status;

	sensor_fake_set_temperature(40);
	zassert_ok(temp_alarm_check(), "first check must succeed");
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	zassert_true(status.is_alarming, "alarm must be active before threshold change");

	zassert_ok(temp_alarm_set_threshold(50), "set_threshold(50) must succeed");
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	zassert_false(status.is_alarming, "set_threshold must clear is_alarming");

	zassert_ok(temp_alarm_check(), "second check must succeed");
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	zassert_false(status.is_alarming, "40 C is below 50 C so alarm stays cleared");
	zassert_equal(status.alarm_count, 1U, "alarm_count must remain 1");
}

/* ============================================================================
 * Test Suite: temp_alarm_reset
 * ============================================================================ */
ZTEST_SUITE(temp_alarm_reset, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_reset, test_reset_clears_state)
{
	struct temp_alarm_status status;

	sensor_fake_set_temperature(40);
	for (int i = 0; i < 3; i++) {
		zassert_ok(temp_alarm_check(), "check %d must succeed", i);
	}

	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	zassert_equal(status.alarm_count, 3U, "expected alarm_count 3 before reset");

	temp_alarm_reset();

	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	zassert_false(status.is_alarming, "is_alarming must be false after reset");
	zassert_equal(status.alarm_count, 0U, "alarm_count must be 0 after reset");
	zassert_equal(status.last_error, 0, "last_error must be 0 after reset");
	zassert_equal(status.last_temp, 40, "last_temp must remain 40 after reset");
}
