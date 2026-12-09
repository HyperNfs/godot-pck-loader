// SPDX-License-Identifier: MIT
#pragma once
#include "drivers/unix/ip_unix.h"

class IPPS4 : public IPUnix {
	GDCLASS(IPPS4, IPUnix);
	static IP *create_ps4();
	void _resolve_hostname(List<IPAddress> &r_addresses, const String &p_hostname, Type p_type = TYPE_ANY) const override;

public:
	static void make_default();
};
