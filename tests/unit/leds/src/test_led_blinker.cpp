#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio/gpio_emul.h>
#include <zephyr/ztest.h>

#include "leds/Led.hpp"
#include "leds/LedBlinker.hpp"

#define STEP_MS 100

static const struct gpio_dt_spec s_green = GPIO_DT_SPEC_GET(DT_ALIAS(led_ok), gpios);
static const struct gpio_dt_spec s_yellow = GPIO_DT_SPEC_GET(DT_ALIAS(led_usr), gpios);
static const struct gpio_dt_spec s_blue = GPIO_DT_SPEC_GET(DT_ALIAS(led_com), gpios);
static const struct gpio_dt_spec s_red = GPIO_DT_SPEC_GET(DT_ALIAS(led_err), gpios);

/* Expect exactly one of green/yellow/blue lit (index 0..2, -1 = none), red always off. */
static void expect_only(int lit)
{
	const struct gpio_dt_spec *all[3] = {&s_green, &s_yellow, &s_blue};

	for (int i = 0; i < 3; i++) {
		zassert_equal(gpio_emul_output_get_dt(all[i]), i == lit ? 1 : 0,
			      "led %d wrong while expecting %d lit", i, lit);
	}
	zassert_equal(gpio_emul_output_get_dt(&s_red), 0, "red (ERR) must stay off");
}

ZTEST_SUITE(led_blinker, NULL, NULL, NULL, NULL, NULL);

/* Sampling happens mid-step (+50 ms margin). */
ZTEST(led_blinker, test_chase_green_yellow_blue_and_red_stays_off)
{
	leds::Led green(s_green), yellow(s_yellow), blue(s_blue);
	leds::LedBlinker blinker(green, yellow, blue, STEP_MS);

	zassert_equal(blinker.start(), 0);
	expect_only(-1); /* all off until the first step */

	k_msleep(STEP_MS + STEP_MS / 2);
	expect_only(0);
	k_msleep(STEP_MS);
	expect_only(1);
	k_msleep(STEP_MS);
	expect_only(2);
	k_msleep(STEP_MS);
	expect_only(0); /* wraps around */
}

ZTEST(led_blinker, test_stop_freezes_the_pattern_and_destruction_is_safe)
{
	leds::Led green(s_green), yellow(s_yellow), blue(s_blue);
	{
		leds::LedBlinker blinker(green, yellow, blue, STEP_MS);

		zassert_equal(blinker.start(), 0);
		k_msleep(STEP_MS + STEP_MS / 2);
		expect_only(0);
		blinker.stop();
		k_msleep(3 * STEP_MS);
		expect_only(0); /* no further steps after stop() */
	} /* destructor with a stopped blinker must not touch freed memory later */
	k_msleep(2 * STEP_MS);
}
