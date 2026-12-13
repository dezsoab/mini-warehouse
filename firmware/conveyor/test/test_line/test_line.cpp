#include <unity.h>
#include <zone.h>

const int ZONES = 3;
const int ZONE_MMM = 100;

void setup() {};
void tearDown() {};

bool sensorSeesPallet(int zone, int palletMM)
{
    // true if the pallet is in the last 20mmm of the zone
    int zoneStart = zone * ZONE_MMM;
    return palletMM > zoneStart + 80 && palletMM < zoneStart + ZONE_MMM;
};

void test_pallet_travels_to_last_zone()
{
    Zone zone[ZONES];
    int palletAtMm = 90; // where the pallet is waiting in mm

    for (int i = 0; i < ZONES; i++)
    {
        zone[i].begin(sensorSeesPallet(i, palletAtMm), 0);
    }

    unsigned int TOTAL_RUN_TIME = 5000;

    for (int nowMs = 0; nowMs < TOTAL_RUN_TIME; nowMs += 10)
    {
        int palletZone = palletAtMm / ZONE_MMM;
        if (zone[palletZone].motorOn())
        {
            palletAtMm++;
        }

        for (int i = 0; i < ZONES; i++)
        {
            ZoneState prevZone = ZoneState::EMPTY;
            ZoneState nextZone = ZoneState::HOLDING;

            if (i > 0)
            {
                prevZone = zone[i - 1].state();
                ;
            }
            if (i < ZONES - 1)
            {
                nextZone = zone[i + 1].state();
            }

            zone[i].update(sensorSeesPallet(i, palletAtMm), prevZone, nextZone, nowMs);
        }
    }

    TEST_ASSERT_TRUE(zone[0].state() == ZoneState::EMPTY);
    TEST_ASSERT_TRUE(zone[1].state() == ZoneState::EMPTY);
    TEST_ASSERT_TRUE(zone[2].state() == ZoneState::HOLDING);
};

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_pallet_travels_to_last_zone);
    return UNITY_END();
};