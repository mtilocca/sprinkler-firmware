#include "wifi/AccessPoint.hpp"

#include <cstring>

#include <zephyr/logging/log.h>
#include <zephyr/net/dhcpv4_server.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_ip.h>
#include <zephyr/net/wifi_mgmt.h>

LOG_MODULE_REGISTER(wifi_ap, LOG_LEVEL_INF);

namespace wifi {

int AccessPoint::start()
{
	struct net_if *iface = net_if_get_wifi_sap();

	if (iface == nullptr) {
		LOG_ERR("no Wi-Fi AP interface");
		return -ENODEV;
	}

	struct in_addr addr, mask;

	if (net_addr_pton(AF_INET, CONFIG_SPRINKLER_AP_IPV4, &addr) ||
	    net_addr_pton(AF_INET, CONFIG_SPRINKLER_AP_NETMASK, &mask)) {
		LOG_ERR("invalid AP address/netmask in Kconfig");
		return -EINVAL;
	}

	/* Address first, so the DHCP server and the web server have something to bind to. */
	net_if_ipv4_set_gw(iface, &addr);
	if (net_if_ipv4_addr_add(iface, &addr, NET_ADDR_MANUAL, 0) == nullptr) {
		LOG_ERR("cannot set AP address");
		return -ENOMEM;
	}
	net_if_ipv4_set_netmask_by_addr(iface, &addr, &mask);

	struct in_addr pool_start = addr;

	pool_start.s4_addr[3] += 10; /* clients get .110, .111, ... */
	int ret = net_dhcpv4_server_start(iface, &pool_start);

	if (ret && ret != -EALREADY) {
		LOG_ERR("DHCP server start failed: %d", ret);
		return ret;
	}

	struct wifi_connect_req_params params = {};

	params.ssid = reinterpret_cast<const uint8_t *>(CONFIG_SPRINKLER_AP_SSID);
	params.ssid_length = strlen(CONFIG_SPRINKLER_AP_SSID);
	params.channel = CONFIG_SPRINKLER_AP_CHANNEL;
	params.band = WIFI_FREQ_BAND_2_4_GHZ;
	if (strlen(CONFIG_SPRINKLER_AP_PSK) > 0) {
		params.psk = reinterpret_cast<const uint8_t *>(CONFIG_SPRINKLER_AP_PSK);
		params.psk_length = strlen(CONFIG_SPRINKLER_AP_PSK);
		params.security = WIFI_SECURITY_TYPE_PSK;
	} else {
		params.security = WIFI_SECURITY_TYPE_NONE;
	}

	ret = net_mgmt(NET_REQUEST_WIFI_AP_ENABLE, iface, &params, sizeof(params));
	if (ret) {
		LOG_ERR("AP enable failed: %d", ret);
		return ret;
	}

	LOG_INF("AP '%s' up, web UI at http://%s:%d/", CONFIG_SPRINKLER_AP_SSID,
		CONFIG_SPRINKLER_AP_IPV4, CONFIG_SPRINKLER_HTTP_PORT);
	return 0;
}

} // namespace wifi
