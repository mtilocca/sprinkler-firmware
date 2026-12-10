#include "webserver/WebServer.hpp"

#include <zephyr/logging/log.h>
#include <zephyr/net/http/server.h>

LOG_MODULE_REGISTER(webserver, LOG_LEVEL_INF);

namespace webserver {

int WebServer::start()
{
	int ret = http_server_start();

	if (ret) {
		LOG_ERR("http_server_start failed: %d", ret);
	}
	return ret;
}

} // namespace webserver
