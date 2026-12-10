#pragma once

namespace wifi {

/** Wi-Fi soft access point with a static address and a DHCP server. */
class AccessPoint {
public:
	/** Bring the AP up (SSID/IP from Kconfig). Returns 0 or a negative errno. */
	int start();
};

} // namespace wifi
