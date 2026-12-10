/* C entry point so http_service.c can reach the C++ BoardInfo class. */
#include "webserver/BoardInfo.hpp"

extern "C" int sprinkler_board_info_json(char *buf, size_t len)
{
	return webserver::BoardInfo::to_json(buf, len);
}
