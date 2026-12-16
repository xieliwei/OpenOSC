#include "openosc/companion/alert_tones.hpp"
#include <unity.h>

using openosc::companion::AlertPolicy;
using openosc::companion::StatusChirp;

void setUp() {}
void tearDown() {}

void test_warning_chirp_is_off_until_enabled_and_then_rate_limited() {
    AlertPolicy policy;
    TEST_ASSERT_FALSE(policy.warningDue(false, true, 1000));
    TEST_ASSERT_FALSE(policy.warningDue(true, false, 1000));
    TEST_ASSERT_TRUE(policy.warningDue(true, true, 1000));
    policy.warningSent(1000);
    TEST_ASSERT_FALSE(policy.warningDue(true, true, 1000 + AlertPolicy::WarningGapMs - 1));
    TEST_ASSERT_TRUE(policy.warningDue(true, true, 1000 + AlertPolicy::WarningGapMs));
    policy.warningSent(1000 + AlertPolicy::WarningGapMs);
    TEST_ASSERT_FALSE(policy.warningDue(true, false, 20000));
    TEST_ASSERT_TRUE(policy.warningDue(true, true, 20000));
}

void test_warning_retries_a_busy_player_without_spamming() {
    AlertPolicy policy;
    TEST_ASSERT_TRUE(policy.warningDue(true, true, 5000));
    TEST_ASSERT_FALSE(policy.warningDue(true, true, 5000 + AlertPolicy::AttemptGapMs - 1));
    TEST_ASSERT_TRUE(policy.warningDue(true, true, 5000 + AlertPolicy::AttemptGapMs));
}

void test_capture_chirp_is_one_edge_and_stays_off_by_default() {
    AlertPolicy policy;
    TEST_ASSERT_FALSE(policy.captureDue(true, false, true, 100));
    TEST_ASSERT_FALSE(policy.captureDue(true, true, true, 100));
    TEST_ASSERT_FALSE(policy.captureDue(false, true, false, 200));
    TEST_ASSERT_FALSE(policy.captureDue(false, true, true, 300));
    TEST_ASSERT_FALSE(policy.captureDue(true, true, false, 400));
    TEST_ASSERT_TRUE(policy.captureDue(true, true, true, 1000));
    policy.captureSent();
    TEST_ASSERT_FALSE(policy.captureDue(true, true, true, 1500));
}

void test_status_chirp_ignores_the_first_sample_and_a_disabled_edge() {
    StatusChirp chirp;
    bool rising = true;
    TEST_ASSERT_FALSE(chirp.edge(true, true, 0, rising));
    TEST_ASSERT_FALSE(chirp.edge(false, false, 1000, rising));
    TEST_ASSERT_TRUE(chirp.edge(true, true, 1000, rising));
    TEST_ASSERT_TRUE(rising);
    TEST_ASSERT_FALSE(chirp.edge(true, false, 1000 + StatusChirp::GapMs - 1, rising));
    TEST_ASSERT_TRUE(chirp.edge(true, false, 1000 + StatusChirp::GapMs, rising));
    TEST_ASSERT_FALSE(rising);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_warning_chirp_is_off_until_enabled_and_then_rate_limited);
    RUN_TEST(test_warning_retries_a_busy_player_without_spamming);
    RUN_TEST(test_capture_chirp_is_one_edge_and_stays_off_by_default);
    RUN_TEST(test_status_chirp_ignores_the_first_sample_and_a_disabled_edge);
    return UNITY_END();
}
