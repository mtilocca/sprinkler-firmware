/*
 * HTTP resources. Plain C on purpose: HTTP_SERVICE_DEFINE / HTTP_RESOURCE_DEFINE are
 * C-only constructs. The one exception to "one class per file".
 *
 *   /          index.html  \
 *   /app.js    app.js       } gzip-embedded from webui/dist
 *   /app.css   app.css     /
 *   /api/info  JSON, built by webserver::BoardInfo
 */
#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/net/http/server.h>
#include <zephyr/net/http/service.h>

extern int sprinkler_board_info_json(char *buf, size_t len); /* webserver/c_api.cpp */

static const uint8_t index_html_gz[] = {
#include "index.html.gz.inc"
};
static const uint8_t app_js_gz[] = {
#include "app.js.gz.inc"
};
static const uint8_t app_css_gz[] = {
#include "app.css.gz.inc"
};

#define STATIC_DETAIL(name, data, mime)                                                            \
	static struct http_resource_detail_static name = {                                         \
		.common = {                                                                        \
			.type = HTTP_RESOURCE_TYPE_STATIC,                                         \
			.bitmask_of_supported_http_methods = BIT(HTTP_GET),                        \
			.content_encoding = "gzip",                                                \
			.content_type = mime,                                                      \
		},                                                                                 \
		.static_data = data,                                                               \
		.static_data_len = sizeof(data),                                                   \
	}

STATIC_DETAIL(index_detail, index_html_gz, "text/html");
STATIC_DETAIL(js_detail, app_js_gz, "text/javascript");
STATIC_DETAIL(css_detail, app_css_gz, "text/css");

static char info_buf[384];

static int info_handler(struct http_client_ctx *client, enum http_transaction_status status,
			const struct http_request_ctx *request_ctx,
			struct http_response_ctx *response_ctx, void *user_data)
{
	ARG_UNUSED(client);
	ARG_UNUSED(request_ctx);
	ARG_UNUSED(user_data);

	if (status != HTTP_SERVER_REQUEST_DATA_FINAL) {
		return 0;
	}

	int n = sprinkler_board_info_json(info_buf, sizeof(info_buf));

	if (n < 0) {
		response_ctx->status = HTTP_500_INTERNAL_SERVER_ERROR;
		response_ctx->final_chunk = true;
		return 0;
	}
	response_ctx->body = (const uint8_t *)info_buf;
	response_ctx->body_len = (size_t)n;
	response_ctx->final_chunk = true;
	return 0;
}

static struct http_resource_detail_dynamic info_detail = {
	.common = {
		.type = HTTP_RESOURCE_TYPE_DYNAMIC,
		.bitmask_of_supported_http_methods = BIT(HTTP_GET),
		.content_type = "application/json",
	},
	.cb = info_handler,
	.user_data = NULL,
};

static uint16_t http_port = CONFIG_SPRINKLER_HTTP_PORT;
HTTP_SERVICE_DEFINE(sprinkler_http, NULL, &http_port, CONFIG_HTTP_SERVER_MAX_CLIENTS, 10, NULL,
		    NULL, NULL);

HTTP_RESOURCE_DEFINE(index_res, sprinkler_http, "/", &index_detail);
HTTP_RESOURCE_DEFINE(js_res, sprinkler_http, "/app.js", &js_detail);
HTTP_RESOURCE_DEFINE(css_res, sprinkler_http, "/app.css", &css_detail);
HTTP_RESOURCE_DEFINE(info_res, sprinkler_http, "/api/info", &info_detail);
