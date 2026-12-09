// SPDX-License-Identifier: MIT
#include "ip_ps4.h"
#include "resolve_ps4.h"

void IPPS4::_resolve_hostname(List<IPAddress> &r_addresses, const String &p_hostname, Type p_type) const {
	if (p_type == TYPE_IPV6) {
		return;
	}
	unsigned char bytes[4];
	// musl expects /etc/resolv.conf, which is absent in the PS4 app sandbox.
	const int rc = ps4_resolve_ipv4(p_hostname.utf8().get_data(), bytes);
	if (rc == 0) {
		IPAddress address;
		address.set_ipv4(bytes);
		r_addresses.push_back(address);
	} else {
		ERR_PRINT(vformat("PS4 native DNS lookup failed for %s: 0x%08x", p_hostname.left(253), (uint32_t)rc));
	}
}

IP *IPPS4::create_ps4() {
	return memnew(IPPS4);
}

void IPPS4::make_default() {
	_create = create_ps4;
}
