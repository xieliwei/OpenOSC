#include "openosc/usb/clock_policy.hpp"
#include "openosc/settings/run_mode.hpp"
#include <unity.h>

using openosc::usb::ClockPolicy;
using openosc::RunModeCount;
using openosc::RunModes;

void setUp() {}
void tearDown() {}

void test_usb_runs_at_200_and_280_only() {
    TEST_ASSERT_EQUAL_UINT32(200000000u, RunModes[ClockPolicy::Mode].coreHz);
    TEST_ASSERT_EQUAL_UINT32(280000000u, RunModes[ClockPolicy::ExperimentalMode].coreHz);
    TEST_ASSERT_TRUE(ClockPolicy::allows(ClockPolicy::Mode));
    TEST_ASSERT_TRUE(ClockPolicy::allows(ClockPolicy::ExperimentalMode));
    TEST_ASSERT_FALSE(ClockPolicy::allows(2));
    TEST_ASSERT_EQUAL_UINT32(360000000u, RunModes[2].coreHz);
    TEST_ASSERT_FALSE(ClockPolicy::allows(RunModeCount));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_usb_runs_at_200_and_280_only);
    return UNITY_END();
}
