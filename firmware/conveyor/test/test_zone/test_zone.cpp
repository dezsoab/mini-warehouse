#include <unity.h>
#include "zone.h"

void setUp() {}

void tearDown() {}

Zone receivingZone()
{
    Zone zone;
    zone.update(false, ZoneState::SENDING, ZoneState::EMPTY);
    return zone;
}

Zone holdingZone()
{
    Zone zone = receivingZone();
    zone.update(true, ZoneState::SENDING, ZoneState::EMPTY);
    return zone;
}

Zone sendingZone()
{
    Zone zone = holdingZone();
    zone.update(true, ZoneState::EMPTY, ZoneState::EMPTY);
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

    zone.update(sensorTriggered, prevZoneState, nextZoneState);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::RECEIVING);
    TEST_ASSERT_TRUE(zone.motorOn());
}

void test_receiving_holds_when_sensor_on()
{
    Zone zone = receivingZone();

    // the pallet arrived so put sensor ON
    zone.update(true, ZoneState::SENDING, ZoneState::EMPTY);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::HOLDING);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_holding_sends_when_next_empty()
{
    Zone zone = holdingZone();

    zone.update(true, ZoneState::EMPTY, ZoneState::EMPTY);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::SENDING);
    TEST_ASSERT_TRUE(zone.motorOn());
}

void test_holding_waits_while_next_busy()
{
    Zone zone = holdingZone();
    zone.update(true, ZoneState::EMPTY, ZoneState::HOLDING);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::HOLDING);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_sending_empties_when_next_holding()
{
    Zone zone = sendingZone();
    zone.update(false, ZoneState::EMPTY, ZoneState::HOLDING);
    TEST_ASSERT_TRUE(zone.state() == ZoneState::EMPTY);
    TEST_ASSERT_FALSE(zone.motorOn());
}

void test_sending_keeps_running_while_sensor_on()
{
    Zone zone = sendingZone();
    zone.update(true, ZoneState::EMPTY, ZoneState::HOLDING);

    TEST_ASSERT_TRUE(zone.state() == ZoneState::SENDING);
    TEST_ASSERT_TRUE(zone.motorOn());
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
    return UNITY_END();
}