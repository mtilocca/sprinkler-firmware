#pragma once

#include <cstddef>

namespace webserver {

/** Builds the JSON served at /api/info (board, firmware, uptime, network). */
class BoardInfo {
public:
	/** Write NUL-terminated JSON into buf. Returns the length, or a negative errno. */
	static int to_json(char *buf, size_t len);
};

} // namespace webserver
