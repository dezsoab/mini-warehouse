# Conveyor zone – state machine

One zone = one belt, one motor, one sensor. Every zone runs this logic
independently and only looks at its own sensor and its neighbours (prev / next).

## Normal flow

```mermaid
stateDiagram-v2
    direction LR
    [*] --> EMPTY
    EMPTY --> RECEIVING: prev SENDING
    RECEIVING --> HOLDING: sensor on
    HOLDING --> SENDING: next EMPTY
    SENDING --> EMPTY: handed over
```

## Errors

```mermaid
stateDiagram-v2
    direction LR
    EMPTY --> ERROR: unexpected pallet
    RECEIVING --> ERROR: no pallet
    HOLDING --> ERROR: pallet lost
    SENDING --> ERROR: not taken
    ERROR --> EMPTY: reset, clear
    ERROR --> HOLDING: reset, occupied
```

## States

| State | Motor |
|---|---|
| EMPTY | off |
| RECEIVING | on |
| HOLDING | off |
| SENDING | on |
| ERROR | off |

## Transitions

| # | From | To | Trigger |
|---|---|---|---|
| 0a | power-on | EMPTY | sensor off |
| 0b | power-on | HOLDING | sensor on (identity unknown, WMS reconciles) |
| 1 | EMPTY | RECEIVING | prev is SENDING |
| 2 | EMPTY | ERROR | sensor on for T_UNEXPECTED without a handover |
| 3 | RECEIVING | HOLDING | sensor on |
| 4 | RECEIVING | ERROR | no pallet within T_TRAVEL |
| 5 | HOLDING | SENDING | next is EMPTY |
| 6 | HOLDING | ERROR | sensor off for T_LOST |
| 7 | SENDING | EMPTY | sensor off and next is HOLDING or SENDING |
| 8 | SENDING | ERROR | next not HOLDING or SENDING within T_TRAVEL |
| 9 | ERROR | EMPTY | reset and sensor off |
| 10 | ERROR | HOLDING | reset and sensor on |

## Scan cycle

Every `loop()` :

1. Read all sensors
2. Update all zone states
3. Write all motor outputs
4. Publish every state change over MQTT

## Constants

| Name | Value | Meaning |
|---|---|---|
| T_DEBOUNCE | 30 ms | normal sensor filter |
| T_UNEXPECTED | 500 ms | longer filter for a pallet appearing without a handover |
| T_LOST | 300 ms | pallet must be gone this long before HOLDING counts it as lost |
| T_TRAVEL | TBD | 2–3× the measured travel time of one zone |


## OUT / IN – SRM interface

OUT and IN have the SRM as neighbour instead of a zone. The SRM puts its fork
under the pallet, so the belt must never move while the fork is engaged.
SRM and conveyor talk directly over MQTT, without the WMS in between.

### Handshake

| Step | SRM | Station |
|---|---|---|
| 1 | sends `REQUEST` | |
| 2 | | answers `READY` (or `BUSY` if not possible) |
| 3 | moves fork in, sets down / lifts, moves fork out | motor off, locked |
| 4 | sends `DONE` | checks sensor, continues |

Topics: `wh/handover/OUT`, `wh/handover/IN`
Payload: `{"msg":"REQUEST","ts":…}` – messages: `REQUEST`, `READY`, `BUSY`, `DONE`

### OUT (SRM sets a pallet down)

```mermaid
stateDiagram-v2
    direction LR
    EMPTY --> RESERVED: SRM REQUEST
    RESERVED --> HOLDING: SRM DONE, sensor on
    HOLDING --> SENDING: next EMPTY
    SENDING --> EMPTY: handed over
```

| # | From | To | Trigger | Answer |
|---|---|---|---|---|
| O1 | EMPTY | RESERVED | SRM `REQUEST` | `READY` |
| O2 | any other state | – | SRM `REQUEST` | `BUSY` |
| O3 | RESERVED | HOLDING | SRM `DONE` and sensor on | |
| O4 | RESERVED | ERROR | SRM `DONE` and sensor off | |
| O5 | RESERVED | ERROR | no `DONE` within T_SRM | |

In RESERVED the motor is off, and a pallet appearing is expected (no T_UNEXPECTED error).
From HOLDING on, OUT works like a normal zone.

### IN (SRM picks a pallet up)

```mermaid
stateDiagram-v2
    direction LR
    EMPTY --> RECEIVING: prev SENDING
    RECEIVING --> HOLDING: sensor on
    HOLDING --> PICKING: SRM REQUEST
    PICKING --> EMPTY: SRM DONE, sensor off
```

| # | From | To | Trigger | Answer |
|---|---|---|---|---|
| I1 | HOLDING | PICKING | SRM `REQUEST` | `READY` |
| I2 | any other state | – | SRM `REQUEST` | `BUSY` |
| I3 | PICKING | EMPTY | SRM `DONE` and sensor off | |
| I4 | PICKING | ERROR | SRM `DONE` and sensor on | |
| I5 | PICKING | ERROR | no `DONE` within T_SRM | |

IN never sends; there is no next zone. Up to HOLDING it works like a normal zone.

### Extra constant

| Name | Value | Meaning |
|---|---|---|
| T_SRM | TBD | max time for one SRM set-down / pick-up, measured later |