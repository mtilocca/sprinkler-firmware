#pragma once

namespace webserver {

/** Starts the HTTP server (resources are registered in http_service.c). */
class WebServer {
public:
	/** Returns 0 or a negative errno. */
	int start();
};

} // namespace webserver
