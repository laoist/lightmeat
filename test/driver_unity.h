// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <unity.h>

#include "driver.h"

// The driver and the fake parts (test/driver.h), for a test: when the driver
// cannot do what it was asked, the test fails and says why.
inline void driverFailed(const std::string& why) { TEST_FAIL_MESSAGE(why.c_str()); }
