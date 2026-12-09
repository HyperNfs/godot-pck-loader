// SPDX-License-Identifier: MIT
#ifndef PS4_PLATFORM_CONFIG_H
#define PS4_PLATFORM_CONFIG_H

#include <alloca.h>
#include <sys/ioctl.h>

// The SDK exposes BSD ioctl constructors but omits this BSD socket request.
#ifndef FIONREAD
#define FIONREAD _IOR('f', 127, int)
#endif

#endif
