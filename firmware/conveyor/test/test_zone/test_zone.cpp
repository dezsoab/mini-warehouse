#include <unity.h>
#include "zone.h"

void setUp() {}

void tearDown() {}

Zone receivingZone()
{
    Zone zone;
    zone.update(false, ZoneState::SENDING, ZoneState::EMPTY, 0);
    return zone;
}

Zone holdingZone()
{
    Zone zone = receivingZone();
    zone.update(true, ZoneState::SENDING, ZoneState::EMPTY, 0);
    return zone;
}

Zone sendingZone()
{
    Zone zone = holdingZone();
    zone.update(true, ZoneState::EMPTY, ZoneState::EMPTY, 0);
    return zone;
}

Zone errorZone()
{
    Zone zone = sendingZone();
    zone.update(true, ZoneState::EMPTY, ZoneState::EMPTY, T_TRAVEL_MS + 1);
    return zone;
}

void test_new_zone_is_empty()
{
    Zone zone;

    TEST_ASSERT_TRUE(zone.state() == ZoneState::EMPTY);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_empty_starts_receiving_when_prev_sending()
{
    Zone zone;

    bool sensorTriggered = false;
    ZoneState prevZoneState = ZoneState::SENDING;
    ZoneState nextZoneState = ZoneState::EMPTY;

    zone.update(sensorTriggered, prevZoneState, nextZoneState, 0);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::RECEIVING);
    TEST_ASSERT_TRUE(zone.motorOn());
}

void test_receiving_holds_when_sensor_on()
{
    Zone zone = receivingZone();

    // the pallet arrived so put sensor ON
    zone.update(true, ZoneState::SENDING, ZoneState::EMPTY, 0);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::HOLDING);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_holding_sends_when_next_empty()
{
    Zone zone = holdingZone();

    zone.update(true, ZoneState::EMPTY, ZoneState::EMPTY, 0);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::SENDING);
    TEST_ASSERT_TRUE(zone.motorOn());
}

void test_holding_waits_while_next_busy()
{
    Zone zone = holdingZone();
    zone.update(true, ZoneState::EMPTY, ZoneState::HOLDING, 0);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::HOLDING);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_sending_empties_when_next_holding()
{
    Zone zone = sendingZone();
    zone.update(false, ZoneState::EMPTY, ZoneState::HOLDING, 0);
    TEST_ASSERT_TRUE(zone.state() == ZoneState::EMPTY);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_sending_keeps_running_while_sensor_on()
{
    Zone zone = sendingZone();
    zone.update(true, ZoneState::EMPTY, ZoneState::HOLDING, 0);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::SENDING);
    TEST_ASSERT_TRUE(zone.motorOn());
}

void test_receiving_errors_after_travel_timeout()
{
    Zone zone = receivingZone();
    zone.update(false, ZoneState::SENDING, ZoneState::EMPTY, T_TRAVEL_MS + 1);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::ERROR);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_receiving_waits_within_travel_time()
{
    const unsigned long start = 60000; // 1 minute after power-on
    Zone zone;
    zone.update(false, ZoneState::SENDING, ZoneState::EMPTY, start);       // starts RECEIVING at 1 minute
    zone.update(false, ZoneState::SENDING, ZoneState::EMPTY, start + 100); // only 100 ms later

    TEST_ASSERT_TRUE(zone.state() == ZoneState::RECEIVING);
}

void test_holding_errors_when_pallet_lost()
{
    Zone zone = holdingZone();

    zone.update(true, ZoneState::EMPTY, ZoneState::HOLDING, 1000);
    zone.update(false, ZoneState::EMPTY, ZoneState::HOLDING, 1000 + T_LOST_MS + 1);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::ERROR);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_holding_ignores_short_sensor_drop()
{
    Zone zone = holdingZone();

    zone.update(true, ZoneState::EMPTY, ZoneState::HOLDING, 1000);        // seen
    zone.update(false, ZoneState::EMPTY, ZoneState::HOLDING, 1000 + 100); // short drop
    zone.update(true, ZoneState::EMPTY, ZoneState::HOLDING, 1000 + 200);  // seen again
    zone.update(false, ZoneState::EMPTY, ZoneState::HOLDING, 1000 + 400); // 200 ms since seen

    TEST_ASSERT_TRUE(zone.state() == ZoneState::HOLDING);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_sending_errors_when_not_taken()
{
    Zone zone = sendingZone();

    zone.update(true, ZoneState::EMPTY, ZoneState::EMPTY, T_TRAVEL_MS + 1);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::ERROR);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_holding_ignores_drop_right_after_arrival()
{
    const unsigned long start = 60000; // 1 minute after power-on
    Zone zone;

    zone.update(false, ZoneState::SENDING, ZoneState::HOLDING, start);        // RECEIVING
    zone.update(true, ZoneState::SENDING, ZoneState::HOLDING, start + 1000);  // pallet arrived -> HOLDING
    zone.update(false, ZoneState::SENDING, ZoneState::HOLDING, start + 1100); // 100 ms wobble

    TEST_ASSERT_TRUE(zone.state() == ZoneState::HOLDING);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_reset_empties_when_clear()
{
    Zone zone = errorZone();

    zone.reset(false, 0);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::EMPTY);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_reset_holds_when_occupied()
{
    Zone zone = errorZone();

    zone.reset(true, 60000);
    zone.update(false, ZoneState::EMPTY, ZoneState::HOLDING, 60000 + 100); // sensor flickers

    TEST_ASSERT_TRUE(zone.state() == ZoneState::HOLDING);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_reset_ignored_without_error()
{
    Zone zone = sendingZone();
    zone.reset(true, 0);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::SENDING);
    TEST_ASSERT_TRUE(zone.motorOn());
}

void test_begin_empty_when_clear()
{
    Zone zone;
    zone.begin(false, 0);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::EMPTY);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_begin_holds_when_occupied()
{
    Zone zone;
    zone.begin(true, 0);
    TEST_ASSERT_TRUE(zone.state() == ZoneState::HOLDING);
    TEST_ASSERT_FALSE(zone.motorOn());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_new_zone_is_empty);
    RUN_TEST(test_empty_starts_receiving_when_prev_sending);
    RUN_TEST(test_receiving_holds_when_sensor_on);
    RUN_TEST(test_holding_sends_when_next_empty);
    RUN_TEST(test_holding_waits_while_next_busy);
    RUN_TEST(test_sending_empties_when_next_holding);
    RUN_TEST(test_sending_keeps_running_while_sensor_on);
    RUN_TEST(test_receiving_errors_after_travel_timeout);
    RUN_TEST(test_receiving_waits_within_travel_time);
    RUN_TEST(test_holding_errors_when_pallet_lost);
    RUN_TEST(test_holding_ignores_short_sensor_drop);
    RUN_TEST(test_holding_ignores_drop_right_after_arrival);
    RUN_TEST(test_sending_errors_when_not_taken);
    RUN_TEST(test_reset_empties_when_clear);
    RUN_TEST(test_reset_holds_when_occupied);
    RUN_TEST(test_reset_ignored_without_error);
    RUN_TEST(test_begin_empty_when_clear);
    RUN_TEST(test_begin_holds_when_occupied);
    return UNITY_END();
}