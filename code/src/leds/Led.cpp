#include "leds/Led.hpp"

namespace leds {

int Led::init()
{
	if (!gpio_is_ready_dt(&spec_)) {
		return -ENODEV;
	}
	on_ = false;
	return gpio_pin_configure_dt(&spec_, GPIO_OUTPUT_INACTIVE);
}

void Led::set(bool on)
{
	on_ = on;
	gpio_pin_set_dt(&spec_, on ? 1 : 0);
}

void Led::toggle()
{
	set(!on_);
}

} // namespace leds
