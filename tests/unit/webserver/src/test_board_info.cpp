#include <cstdio>
#include <cstring>

#include <zephyr/ztest.h>

#include "webserver/BoardInfo.hpp"

ZTEST_SUITE(board_info, NULL, NULL, NULL, NULL, NULL);

ZTEST(board_info, test_json_has_every_field_the_ui_reads)
{
	char buf[384];
	/* keep in sync with code/webui/src/api.ts and docs/api/info.schema.json */
	const char *keys[] = {"board", "soc",      "flash_mb", "firmware", "zephyr",
			      "built", "uptime_s", "ssid",     "ip",       "valves"};

	int n = webserver::BoardInfo::to_json(buf, sizeof(buf));

	zassert_true(n > 0);
	zassert_equal((size_t)n, strlen(buf));
	zassert_equal(buf[0], '{');
	zassert_equal(buf[n - 1], '}');
	for (const char *k : keys) {
		char pat[32];

		snprintf(pat, sizeof(pat), "\"%s\":", k);
		zassert_not_null(strstr(buf, pat), "missing key %s in %s", k, buf);
	}
}

ZTEST(board_info, test_json_carries_the_configured_network_values)
{
	char buf[384];

	zassert_true(webserver::BoardInfo::to_json(buf, sizeof(buf)) > 0);
	zassert_not_null(strstr(buf, "\"ssid\":\"" CONFIG_SPRINKLER_AP_SSID "\""));
	zassert_not_null(strstr(buf, "\"ip\":\"" CONFIG_SPRINKLER_AP_IPV4 "\""));
	zassert_not_null(strstr(buf, "\"firmware\":\"" CONFIG_SPRINKLER_FW_VERSION "\""));
}

ZTEST(board_info, test_too_small_buffer_is_an_error_not_a_truncation)
{
	char buf[16];

	zassert_equal(webserver::BoardInfo::to_json(buf, sizeof(buf)), -ENOMEM);
}
