/*
 * temp_alarm - Error-path unit tests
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
 * Test Suite: temp_alarm_sensor_errors
 * ============================================================================ */
ZTEST_SUITE(temp_alarm_sensor_errors, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_sensor_errors, test_fetch_error_propagates)
{
	struct temp_alarm_status status;

	fake_sensor_sample_fetch_fake.return_val = -EIO;

	zassert_equal(temp_alarm_check(), -EIO, "check must return -EIO on fetch failure");
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");

	zassert_equal(status.last_error, -EIO, "last_error must be -EIO");
	zassert_equal(fake_sensor_channel_get_fake.call_count, 0U,
		      "channel_get must not be called when sample_fetch fails");
}

ZTEST(temp_alarm_sensor_errors, test_channel_get_error_propagates)
{
	struct temp_alarm_status status;

	fake_sensor_channel_get_fake.custom_fake = NULL;
	fake_sensor_channel_get_fake.return_val = -EIO;

	zassert_equal(temp_alarm_check(), -EIO, "check must return -EIO on channel_get failure");
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");

	zassert_equal(status.last_error, -EIO, "last_error must be -EIO");
	zassert_equal(fake_sensor_sample_fetch_fake.call_count, 1U,
		      "sample_fetch must still have been called once");
}

ZTEST(temp_alarm_sensor_errors, test_fail_then_recover)
{
	struct temp_alarm_status status;
	int fetch_returns[] = { -EIO, 0 };

	SET_RETURN_SEQ(fake_sensor_sample_fetch, fetch_returns, ARRAY_SIZE(fetch_returns));
	sensor_fake_set_temperature(20);

	zassert_equal(temp_alarm_check(), -EIO, "first check must fail with -EIO");
	zassert_ok(temp_alarm_check(), "second check must recover and return 0");

	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	zassert_equal(status.last_temp, 20, "last_temp must update to 20 on recovery");
	zassert_false(status.is_alarming, "is_alarming must be false at 20 C");
	zassert_equal(status.last_error, -EIO, "last_error must remain -EIO until reset");
}

/* ============================================================================
 * Test Suite: temp_alarm_invalid_input
 * ============================================================================ */
ZTEST_SUITE(temp_alarm_invalid_input, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_invalid_input, test_get_status_null)
{
	zassert_equal(temp_alarm_get_status(NULL), -EINVAL,
		      "get_status(NULL) must return -EINVAL");
}

ZTEST(temp_alarm_invalid_input, test_init_without_device)
{
	zassert_equal(temp_alarm_init(NULL, 30), -ENODEV,
		      "init(NULL, 30) must return -ENODEV");
}

ZTEST(temp_alarm_invalid_input, test_init_threshold_out_of_range)
{
	zassert_equal(temp_alarm_init(&fake_sensor_dev, -1), -EINVAL,
		      "init with -1 must return -EINVAL");
	zassert_equal(temp_alarm_init(&fake_sensor_dev, 101), -EINVAL,
		      "init with 101 must return -EINVAL");
}

ZTEST(temp_alarm_invalid_input, test_set_threshold_out_of_range)
{
	struct temp_alarm_status status;

	zassert_equal(temp_alarm_set_threshold(-1), -EINVAL,
		      "set_threshold(-1) must return -EINVAL");
	zassert_equal(temp_alarm_set_threshold(101), -EINVAL,
		      "set_threshold(101) must return -EINVAL");

	sensor_fake_set_temperature(35);
	zassert_ok(temp_alarm_check(), "check must succeed");
	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");
	zassert_true(status.is_alarming, "30 C threshold must still trigger alarm at 35 C");
}
