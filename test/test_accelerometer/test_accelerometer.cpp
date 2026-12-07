#include <unity.h>
#include <cmath>
#include <cstdint>

// Constants from main.cpp
const float SLEEP_THRESHOLD = 0.2f;
const float SHAKE_THRESHOLD = 1.5f;
const float WAKE_THRESHOLD = 0.08f;

// Test globals
bool useShakeSensitivity = false;
float lastAccelDeltaX = 0.0f;
float lastAccelDeltaY = 0.0f;
float lastAccelDeltaZ = 0.0f;
bool lastMotionAboveShake = false;
bool lastMotionAboveSleep = false;
bool lastMotionAboveWake = false;

// Functions under test
float getCurrentThreshold()
{
    return useShakeSensitivity ? SHAKE_THRESHOLD : SLEEP_THRESHOLD;
}

bool checkMotionAboveThreshold(float deltaX, float deltaY, float deltaZ, float threshold)
{
    return (deltaX > threshold) || (deltaY > threshold) || (deltaZ > threshold);
}

bool checkWakeMotion(float deltaX, float deltaY, float deltaZ)
{
    return (deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ) >
           (WAKE_THRESHOLD * WAKE_THRESHOLD);
}

void updateMotionFlags(float deltaX, float deltaY, float deltaZ)
{
    lastAccelDeltaX = deltaX;
    lastAccelDeltaY = deltaY;
    lastAccelDeltaZ = deltaZ;
    
    lastMotionAboveShake = checkMotionAboveThreshold(deltaX, deltaY, deltaZ, SHAKE_THRESHOLD);
    lastMotionAboveSleep = checkMotionAboveThreshold(deltaX, deltaY, deltaZ, SLEEP_THRESHOLD);
    lastMotionAboveWake = checkWakeMotion(deltaX, deltaY, deltaZ);
}

float calculateAccelDelta(float current, float previous)
{
    return fabs(current - previous);
}

void setUp(void)
{
    // Reset state before each test
    useShakeSensitivity = false;
    lastAccelDeltaX = 0.0f;
    lastAccelDeltaY = 0.0f;
    lastAccelDeltaZ = 0.0f;
    lastMotionAboveShake = false;
    lastMotionAboveSleep = false;
    lastMotionAboveWake = false;
}

void tearDown(void)
{
    // Clean up after each test
}

void test_threshold_constants(void)
{
    // Verify threshold constants are defined correctly
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.2f, SLEEP_THRESHOLD);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.5f, SHAKE_THRESHOLD);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.08f, WAKE_THRESHOLD);
}

void test_getCurrentThreshold_shake_mode(void)
{
    useShakeSensitivity = true;
    float threshold = getCurrentThreshold();
    TEST_ASSERT_FLOAT_WITHIN(0.001f, SHAKE_THRESHOLD, threshold);
}

void test_getCurrentThreshold_sleep_mode(void)
{
    useShakeSensitivity = false;
    float threshold = getCurrentThreshold();
    TEST_ASSERT_FLOAT_WITHIN(0.001f, SLEEP_THRESHOLD, threshold);
}

void test_calculateAccelDelta_positive_difference(void)
{
    float delta = calculateAccelDelta(5.0f, 2.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.0f, delta);
}

void test_calculateAccelDelta_negative_difference(void)
{
    float delta = calculateAccelDelta(2.0f, 5.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.0f, delta);
}

void test_calculateAccelDelta_zero_difference(void)
{
    float delta = calculateAccelDelta(5.0f, 5.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, delta);
}

void test_checkMotionAboveThreshold_all_below(void)
{
    bool result = checkMotionAboveThreshold(0.5f, 0.5f, 0.5f, 1.0f);
    TEST_ASSERT_FALSE(result);
}

void test_checkMotionAboveThreshold_x_above(void)
{
    bool result = checkMotionAboveThreshold(1.5f, 0.5f, 0.5f, 1.0f);
    TEST_ASSERT_TRUE(result);
}

void test_checkMotionAboveThreshold_y_above(void)
{
    bool result = checkMotionAboveThreshold(0.5f, 1.5f, 0.5f, 1.0f);
    TEST_ASSERT_TRUE(result);
}

void test_checkMotionAboveThreshold_z_above(void)
{
    bool result = checkMotionAboveThreshold(0.5f, 0.5f, 1.5f, 1.0f);
    TEST_ASSERT_TRUE(result);
}

void test_checkMotionAboveThreshold_all_above(void)
{
    bool result = checkMotionAboveThreshold(1.5f, 1.5f, 1.5f, 1.0f);
    TEST_ASSERT_TRUE(result);
}

void test_checkMotionAboveThreshold_exactly_at_threshold(void)
{
    // At threshold should be false (need to be ABOVE)
    bool result = checkMotionAboveThreshold(1.0f, 1.0f, 1.0f, 1.0f);
    TEST_ASSERT_FALSE(result);
}

void test_updateMotionFlags_no_motion(void)
{
    updateMotionFlags(0.03f, 0.03f, 0.03f);
    
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.03f, lastAccelDeltaX);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.03f, lastAccelDeltaY);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.03f, lastAccelDeltaZ);
    TEST_ASSERT_FALSE(lastMotionAboveShake);
    TEST_ASSERT_FALSE(lastMotionAboveSleep);
    TEST_ASSERT_FALSE(lastMotionAboveWake);
}

void test_updateMotionFlags_shake_detected(void)
{
    updateMotionFlags(2.0f, 0.5f, 0.5f);
    
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.0f, lastAccelDeltaX);
    TEST_ASSERT_TRUE(lastMotionAboveShake);
    TEST_ASSERT_TRUE(lastMotionAboveSleep);
    TEST_ASSERT_TRUE(lastMotionAboveWake);
}

void test_updateMotionFlags_sleep_threshold_motion(void)
{
    updateMotionFlags(0.5f, 0.0f, 0.0f);
    
    TEST_ASSERT_FALSE(lastMotionAboveShake);
    TEST_ASSERT_TRUE(lastMotionAboveSleep);
    TEST_ASSERT_TRUE(lastMotionAboveWake);
}

void test_wake_motion_detects_small_combined_axis_changes(void)
{
    updateMotionFlags(0.06f, 0.06f, 0.0f);

    TEST_ASSERT_FALSE(lastMotionAboveShake);
    TEST_ASSERT_FALSE(lastMotionAboveSleep);
    TEST_ASSERT_TRUE(lastMotionAboveWake);
}

void test_motion_detection_multiple_axes(void)
{
    // Test motion on multiple axes
    updateMotionFlags(1.6f, 1.3f, 0.8f);
    
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.6f, lastAccelDeltaX);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.2f, lastAccelDeltaY);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.8f, lastAccelDeltaZ);
    TEST_ASSERT_TRUE(lastMotionAboveShake);
}

void test_motion_detection_precision(void)
{
    // Test with very small values near threshold
    updateMotionFlags(1.01f, 0.99f, 0.5f);
    
    TEST_ASSERT_FALSE(lastMotionAboveShake);
    TEST_ASSERT_TRUE(lastMotionAboveSleep);
}

void test_motion_detection_zero_values(void)
{
    updateMotionFlags(0.0f, 0.0f, 0.0f);
    
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, lastAccelDeltaX);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, lastAccelDeltaY);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, lastAccelDeltaZ);
    TEST_ASSERT_FALSE(lastMotionAboveShake);
    TEST_ASSERT_FALSE(lastMotionAboveSleep);
    TEST_ASSERT_FALSE(lastMotionAboveWake);
}

void test_threshold_switching(void)
{
    // Test switching between shake and sleep thresholds
    useShakeSensitivity = true;
    TEST_ASSERT_FLOAT_WITHIN(0.001f, SHAKE_THRESHOLD, getCurrentThreshold());
    
    useShakeSensitivity = false;
    TEST_ASSERT_FLOAT_WITHIN(0.001f, SLEEP_THRESHOLD, getCurrentThreshold());
    
    useShakeSensitivity = true;
    TEST_ASSERT_FLOAT_WITHIN(0.001f, SHAKE_THRESHOLD, getCurrentThreshold());
}

void setup()
{
    UNITY_BEGIN();
    
    RUN_TEST(test_threshold_constants);
    RUN_TEST(test_getCurrentThreshold_shake_mode);
    RUN_TEST(test_getCurrentThreshold_sleep_mode);
    RUN_TEST(test_calculateAccelDelta_positive_difference);
    RUN_TEST(test_calculateAccelDelta_negative_difference);
    RUN_TEST(test_calculateAccelDelta_zero_difference);
    RUN_TEST(test_checkMotionAboveThreshold_all_below);
    RUN_TEST(test_checkMotionAboveThreshold_x_above);
    RUN_TEST(test_checkMotionAboveThreshold_y_above);
    RUN_TEST(test_checkMotionAboveThreshold_z_above);
    RUN_TEST(test_checkMotionAboveThreshold_all_above);
    RUN_TEST(test_checkMotionAboveThreshold_exactly_at_threshold);
    RUN_TEST(test_updateMotionFlags_no_motion);
    RUN_TEST(test_updateMotionFlags_shake_detected);
    RUN_TEST(test_updateMotionFlags_sleep_threshold_motion);
    RUN_TEST(test_wake_motion_detects_small_combined_axis_changes);
    RUN_TEST(test_motion_detection_multiple_axes);
    RUN_TEST(test_motion_detection_precision);
    RUN_TEST(test_motion_detection_zero_values);
    RUN_TEST(test_threshold_switching);
    
    UNITY_END();
}

int main()
{
    setup();
    return 0;
}

void loop()
{
    // Unity tests run once
}
