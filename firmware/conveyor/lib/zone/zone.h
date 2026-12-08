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

class Zone
{
public:
    ZoneState state() const { return state_; }
    bool motorOn() const { return state_ == ZoneState::RECEIVING || state_ == ZoneState::SENDING; }
    void update(bool sensorOn, ZoneState prevZoneState, ZoneState nextZoneState, unsigned long nowMs)
    {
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
            }
            else if (nowMs - stateSinceMs_ > T_TRAVEL_MS)
            {
                enter(ZoneState::ERROR, nowMs);
            }
            break;

        case ZoneState::HOLDING:
            if (nextZoneState == ZoneState::EMPTY)
            {
                enter(ZoneState::SENDING, nowMs);
            }
            break;
        case ZoneState::SENDING:
            if (!sensorOn && (nextZoneState == ZoneState::SENDING || nextZoneState == ZoneState::HOLDING))
            {
                enter(ZoneState::EMPTY, nowMs);
            }
            break;
        default:
            break;
        }
    }

private:
    void enter(ZoneState newState, unsigned long nowMs)
    {
        state_ = newState;
        stateSinceMs_ = nowMs;
    }
    ZoneState state_ = ZoneState::EMPTY;
    unsigned long stateSinceMs_ = 0;
};