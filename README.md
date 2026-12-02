# Mini Warehouse

A model of an automated pallet warehouse: conveyors, a stacker crane (SRM) and my own warehouse management system (WMS).
- Pallets, conveyors and rack levels are built at `1:20 scale`;
- The rack is a shortened section (5 levels × 10 columns per side).

All hardware and code built by Dezső Binder.

## Status

| Milestone | Goal | Status |
|---|---|---|
| M1 | One conveyor zone: pallet stops at the sensor | ⏳ |
| M2 | Two zones with accumulation + MQTT events | ⬜ |
| M3 | Infeed line | ⬜ |
| M4 | Conveyor loop with turntables | ⬜ |
| M5 | Stacker crane (SRM) | ⬜ |
| M6 | WMS: locations, orders, rack view | ⬜ |

## How it works

| Layer | Technology |
|---|---|
| Mechanics | 3D-printed (PETG, TPU belts), 1:20 Euro pallets (60 × 40 mm) |
| Controllers | ESP32 per machine (conveyors, SRM), C++ / PlatformIO |
| Messaging | MQTT (Mosquitto) |
| WMS | Spring Boot + web UI, PostgreSQL |
| Hosting | Docker Compose on a Raspberry Pi 5 |

## Conventions

### Conveyor elements

| Code | Meaning |
|---|---|
| `IN` | Infeed position (SRM picks up) |
| `OUT` | Outfeed position (SRM drops off) |
| `CVxx` | Conveyor zone |
| `TTxx` | Turntable |

Pallet flow:

    OUT → TT01 → CV01 → CV02 → CV03 → CV04 → TT02 → IN

### Storage locations

`AA-S-CC-LL` → `01-A-03-02` = aisle 01, side A, column 03, level 02

## MQTT topics
> Draft v0.1. Grows with the project; changes go through pull requests.

All messages are JSON. Timestamps (`ts`) are Unix time in milliseconds.
`{zone}` is one conveyor element: `OUT`, `TT01`, `CV01` … `CV04`, `TT02`, `IN`.

| Topic | From → to | Payload | QoS | Retained |
|---|---|---|---|---|
| `wh/conveyor/{zone}/state` | ESP32 → WMS | `{"state":"HOLDING","ts":1796245242123}` | 1 | yes |
| `wh/conveyor/{zone}/error` | ESP32 → WMS | `{"code":"TIMEOUT","ts":1796245242123}` | 1 | no |
| `wh/conveyor/cmd` | WMS → ESP32 | `{"id":42,"cmd":"START","zone":"CV01","ts":1796245242123}` | 1 | no |
| `wh/conveyor/status` | ESP32 / broker (Last Will) | `"online"` / `"offline"` | 1 | yes |

### Zone states

| State | Meaning | Motor |
|---|---|---|
| `EMPTY` | No pallet in the zone | off |
| `RECEIVING` | Pallet is coming in, not yet at the sensor | on |
| `HOLDING` | Pallet stopped at the sensor, waiting | off |
| `SENDING` | Handing the pallet to the next zone | on |
| `ERROR` | Timeout or sensor fault, needs a reset | off |

A handover always looks like this:
`CV01 SENDING + CV02 RECEIVING → CV02 HOLDING, CV01 EMPTY`

### Rules

- **QoS 1** everywhere: messages are never lost but may arrive twice.
  Commands carry an `id`, so the ESP32 ignores duplicates.
- **States are retained**, so a restarted WMS immediately knows every zone.
  Errors are not retained, so old errors are not replayed.
- **Last Will:** on connect the ESP32 publishes `online` and registers
  `offline` as its will. If it disappears, the broker publishes `offline`.
- **Tracking:** the WMS owns the load unit (LU) IDs and keeps a map
  zone → LU. The ESP32 only reports states.

## Repository

| Folder | Content |
|---|---|
| `firmware/` | ESP32 code |
| `wms/` | Backend + web UI |
| `infrastructure/` | Docker Compose (Mosquitto, WMS, PostgreSQL) |