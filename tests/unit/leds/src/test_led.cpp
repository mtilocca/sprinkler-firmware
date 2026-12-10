#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio/gpio_emul.h>
#include <zephyr/ztest.h>

#include "leds/Led.hpp"

static const struct gpio_dt_spec spec = GPIO_DT_SPEC_GET(DT_ALIAS(led_ok), gpios);

ZTEST_SUITE(led, NULL, NULL, NULL, NULL, NULL);

ZTEST(led, test_init_leaves_led_off)
{
	leds::Led led(spec);

	zassert_equal(led.init(), 0);
	zassert_false(led.is_on());
	zassert_equal(gpio_emul_output_get_dt(&spec), 0);
}

ZTEST(led, test_set_drives_the_pin)
{
	leds::Led led(spec);

	zassert_equal(led.init(), 0);
	led.set(true);
	zassert_true(led.is_on());
	zassert_equal(gpio_emul_output_get_dt(&spec), 1);
	led.set(false);
	zassert_false(led.is_on());
	zassert_equal(gpio_emul_output_get_dt(&spec), 0);
}

ZTEST(led, test_toggle_flips_state)
{
	leds::Led led(spec);

	zassert_equal(led.init(), 0);
	led.toggle();
	zassert_equal(gpio_emul_output_get_dt(&spec), 1);
	led.toggle();
	zassert_equal(gpio_emul_output_get_dt(&spec), 0);
}

ZTEST(led, test_init_turns_a_lit_led_off_again)
{
	leds::Led led(spec);

	zassert_equal(led.init(), 0);
	led.set(true);
	zassert_equal(led.init(), 0); /* re-init must not leave it lit */
	zassert_false(led.is_on());
	zassert_equal(gpio_emul_output_get_dt(&spec), 0);
}
