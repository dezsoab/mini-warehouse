#pragma once

enum class ZoneState
{
    EMPTY,
    RECEIVING,
    HOLDING,
    SENDING,
    ERROR
};

class Zone
{
public:
    ZoneState state() const { return state_; }
    bool motorOn() const { return state_ == ZoneState::RECEIVING || state_ == ZoneState::SENDING; }
    void update(bool sensorOn, ZoneState prevZoneState, ZoneState nextZoneState)
    {
        switch (state_)
        {
        case ZoneState::EMPTY:
            if (prevZoneState == ZoneState::SENDING)
            {
                state_ = ZoneState::RECEIVING;
            }
            break;

        case ZoneState::RECEIVING:
            if (sensorOn)
            {
                state_ = ZoneState::HOLDING;
            }
            break;

        case ZoneState::HOLDING:
            if (nextZoneState == ZoneState::EMPTY)
            {
                state_ = ZoneState::SENDING;
            }
            break;
        case ZoneState::SENDING:
            if (!sensorOn && (nextZoneState == ZoneState::SENDING || nextZoneState == ZoneState::HOLDING))
            {
                state_ = ZoneState::EMPTY;
            }
            break;
        default:
            break;
        }
    }

private:
    ZoneState state_ = ZoneState::EMPTY;
};