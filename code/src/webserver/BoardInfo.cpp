#include "webserver/BoardInfo.hpp"

#include <cstdio>

#include <zephyr/kernel.h>
#include <zephyr/version.h>

namespace webserver {

int BoardInfo::to_json(char *buf, size_t len)
{
	int n = snprintf(buf, len,
			 "{\"board\":\"Sprinkler controller Rev C\","
			 "\"soc\":\"ESP32-S3-WROOM-1-N8\","
			 "\"flash_mb\":8,"
			 "\"firmware\":\"%s\","
			 "\"zephyr\":\"%s\","
			 "\"built\":\"%s %s\","
			 "\"uptime_s\":%lld,"
			 "\"ssid\":\"%s\","
			 "\"ip\":\"%s\","
			 "\"valves\":4}",
			 CONFIG_SPRINKLER_FW_VERSION, KERNEL_VERSION_STRING, __DATE__, __TIME__,
			 static_cast<long long>(k_uptime_get() / 1000), CONFIG_SPRINKLER_AP_SSID,
			 CONFIG_SPRINKLER_AP_IPV4);

	return (n < 0 || static_cast<size_t>(n) >= len) ? -ENOMEM : n;
}

} // namespace webserver
