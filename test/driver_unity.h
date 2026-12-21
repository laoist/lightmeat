// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <unity.h>

#include "driver.h"

// The driver (test/driver.h) and the fake parts (lib/meter/fake_parts.h), for
// a test: when the driver cannot do what it was asked, or the fake parts are
// used as real ones never are, the test fails and says why.
inline void driverFailed(const std::string& why) { TEST_FAIL_MESSAGE(why.c_str()); }
