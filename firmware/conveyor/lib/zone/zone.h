#pragma once

enum class ZoneState
{
    EMPTY,
    RECEIVING,
    HOLDING,
    SENDING,
    ERROR
};

constexpr unsigned long T_TRAVEL_MS = 5000;
constexpr unsigned long T_LOST_MS = 300;

class Zone
{
public:
    ZoneState state() const { return state_; }
    bool motorOn() const { return state_ == ZoneState::RECEIVING || state_ == ZoneState::SENDING; }
    void reset(bool sensorOn, unsigned long nowMs)
    {
        if (state_ != ZoneState::ERROR)
        {
            return;
        }

        startFromSensor(sensorOn, nowMs);
    };

    void update(bool sensorOn, ZoneState prevZoneState, ZoneState nextZoneState, unsigned long nowMs)
    {
        bool nextHasPallet = nextZoneState == ZoneState::SENDING || nextZoneState == ZoneState::HOLDING;

        switch (state_)
        {
        case ZoneState::EMPTY:
            if (prevZoneState == ZoneState::SENDING)
            {
                enter(ZoneState::RECEIVING, nowMs);
            }
            break;

        case ZoneState::RECEIVING:
            if (sensorOn)
            {
                enter(ZoneState::HOLDING, nowMs);
                lastSeenMs_ = nowMs; // just saw the pallet arrive
            }
            else if (nowMs - stateSinceMs_ > T_TRAVEL_MS)
            {
                enter(ZoneState::ERROR, nowMs);
            }
            break;

        case ZoneState::HOLDING:
            if (sensorOn)
            {
                lastSeenMs_ = nowMs;
            }

            if (nowMs - lastSeenMs_ > T_LOST_MS)
            {
                enter(ZoneState::ERROR, nowMs);
                break;
            }

            if (nextZoneState == ZoneState::EMPTY)
            {
                enter(ZoneState::SENDING, nowMs);
            }
            break;
        case ZoneState::SENDING:
            if (!sensorOn && nextHasPallet)
            {
                enter(ZoneState::EMPTY, nowMs);
            }
            else if (!nextHasPallet && nowMs - stateSinceMs_ > T_TRAVEL_MS)
            {
                enter(ZoneState::ERROR, nowMs);
            }
            break;
        default:
            break;
        }
    };
    void begin(bool sensorOn, unsigned long nowMs)
    {
        startFromSensor(sensorOn, nowMs);
    }

private:
    void enter(ZoneState newState, unsigned long nowMs)
    {
        state_ = newState;
        stateSinceMs_ = nowMs;
    }

    void startFromSensor(bool sensorOn, unsigned long nowMs)
    {
        if (sensorOn)
        {
            enter(ZoneState::HOLDING, nowMs);
            lastSeenMs_ = nowMs;
        }
        else
        {
            enter(ZoneState::EMPTY, nowMs);
        }
    }

    ZoneState state_ = ZoneState::EMPTY;
    unsigned long stateSinceMs_ = 0;
    unsigned long lastSeenMs_ = 0;
};