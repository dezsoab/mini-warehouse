# Turntable – state machine

A turntable (TT01, TT02) = one conveyor zone on a plate that a servo rotates by 90°.
It receives at 0° (home) and sends at 90°. The belt always runs forward.

## Normal flow

```mermaid
stateDiagram-v2
    direction LR
    [*] --> EMPTY
    EMPTY --> RECEIVING: prev SENDING
    RECEIVING --> HOLDING: sensor on
    HOLDING --> ROTATING: prev EMPTY
    ROTATING --> WAITING: T_ROTATE over
    WAITING --> SENDING: next EMPTY
    SENDING --> ROTATING_BACK: handed over
    ROTATING_BACK --> EMPTY: T_ROTATE over
```

## Errors

```mermaid
stateDiagram-v2
    direction LR
    EMPTY --> ERROR: unexpected pallet
    RECEIVING --> ERROR: no pallet
    HOLDING --> ERROR: pallet lost
    ROTATING --> ERROR: pallet lost
    WAITING --> ERROR: pallet lost
    SENDING --> ERROR: not taken
    ROTATING_BACK --> ERROR: unexpected pallet
    ERROR --> ROTATING_BACK: reset, clear
    ERROR --> HOLDING: reset, occupied at 0°
    ERROR --> WAITING: reset, occupied at 90°
```

## States

| State | Motor | Angle |
|---|---|---|
| EMPTY | off | 0° |
| RECEIVING | on | 0° |
| HOLDING | off | 0° |
| ROTATING | off | → 90° |
| WAITING | off | 90° |
| SENDING | on | 90° |
| ROTATING_BACK | off | → 0° |
| ERROR | off | stays |

## Transitions

| # | From | To | Trigger | Action |
|---|---|---|---|---|
| 0a | power-on | EMPTY | sensor off | servo → 0° |
| 0b | power-on | HOLDING | sensor on (identity unknown, WMS reconciles) | servo → 0° |
| 1 | EMPTY | RECEIVING | prev is SENDING | |
| 2 | EMPTY | ERROR | sensor on for T_UNEXPECTED without a handover | |
| 3 | RECEIVING | HOLDING | sensor on | |
| 4 | RECEIVING | ERROR | no pallet within T_TRAVEL | |
| 5 | HOLDING | ROTATING | prev is EMPTY (handover finished) | servo → 90° |
| 6 | HOLDING | ERROR | sensor off for T_LOST | |
| 7 | ROTATING | WAITING | T_ROTATE over | |
| 8 | ROTATING | ERROR | sensor off for T_LOST | |
| 9 | WAITING | SENDING | next is EMPTY | |
| 10 | WAITING | ERROR | sensor off for T_LOST | |
| 11 | SENDING | ROTATING_BACK | sensor off and next has the pallet | servo → 0° |
| 12 | SENDING | ERROR | next does not have the pallet within T_TRAVEL | |
| 13 | ROTATING_BACK | EMPTY | T_ROTATE over | |
| 14 | ROTATING_BACK | ERROR | sensor on for T_UNEXPECTED | |
| 15 | ERROR | ROTATING_BACK | reset and sensor off | servo → 0° |
| 16 | ERROR | HOLDING | reset and sensor on, angle 0° | |
| 17 | ERROR | WAITING | reset and sensor on, angle 90° | |


## Constants

| Name | Value | Meaning |
|---|---|---|
| T_ROTATE | TBD | 2× the measured servo move time|
| ANGLE_HOME | 0° | receive position, calibrated per turntable |
| ANGLE_TURNED | 90° | send position, calibrated per turntable |

T_DEBOUNCE, T_UNEXPECTED, T_LOST and T_TRAVEL: see conveyor-state-machine.md.