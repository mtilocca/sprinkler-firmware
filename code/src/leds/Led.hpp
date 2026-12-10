#pragma once

#include <zephyr/drivers/gpio.h>

namespace leds {

/** One active-high LED, addressed through a devicetree gpio spec. */
class Led {
public:
	explicit Led(const struct gpio_dt_spec &spec) : spec_(spec) {}

	/** Configure the pin as output, off. Returns 0 or a negative errno. */
	int init();
	void set(bool on);
	void toggle();
	bool is_on() const { return on_; }

private:
	struct gpio_dt_spec spec_;
	bool on_ = false;
};

} // namespace leds
