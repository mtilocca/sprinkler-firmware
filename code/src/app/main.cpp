#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "leds/Led.hpp"
#include "leds/LedBlinker.hpp"
#include "webserver/WebServer.hpp"
#include "wifi/AccessPoint.hpp"

LOG_MODULE_REGISTER(app, LOG_LEVEL_INF);

namespace {

leds::Led led_green(GPIO_DT_SPEC_GET(DT_ALIAS(led_ok), gpios));
leds::Led led_yellow(GPIO_DT_SPEC_GET(DT_ALIAS(led_usr), gpios));
leds::Led led_blue(GPIO_DT_SPEC_GET(DT_ALIAS(led_com), gpios));
leds::LedBlinker blinker(led_green, led_yellow, led_blue, 300);

wifi::AccessPoint access_point;
webserver::WebServer web_server;

} // namespace

int main()
{
	LOG_INF("sprinkler firmware %s", CONFIG_SPRINKLER_FW_VERSION);

	/* Step 1 has no valve code yet. Once valves exist they are forced off right here, first. */

	if (blinker.start()) {
		LOG_ERR("LED init failed");
	}
	if (access_point.start()) {
		LOG_ERR("Wi-Fi AP failed");
	}
	if (web_server.start()) {
		LOG_ERR("web server failed");
	}
	return 0;
}
