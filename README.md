# Mini Warehouse

A model of an automated pallet warehouse: conveyors, a stacker crane (SRM) and my own
warehouse management system (WMS).

- Pallets are built at about **1:17** (Euro pallet → 70 × 47 × 13 mm).
- The rack is a shortened section: **8 columns × 5 levels × 2 sides = 80 slots**.
- Pallets travel long side first and are stored short side facing the aisle.

All hardware and code built by Dezső Binder.

## Status

| Milestone | Goal | Status |
|---|---|---|
| M0 | Repo, Mosquitto, dev environment, state machine specs | ✅ |
| M1 | One conveyor zone: pallet stops at the sensor | ⏳ |
| M2 | ESP32 ↔ MQTT ↔ WMS: states in the database, pallet IDs | ⬜ |
| M3 | Full conveyor line: 6 zones + 2 turntables, accumulation | ⬜ |
| M4 | WMS logic + UI: orders, dispatcher, rack view, simulator | ⬜ |
| M5 | Stacker crane (SRM): fork, lift, travel, homing | ⬜ |
| M6 | Full warehouse: store / retrieve by click, relocation, recovery | ⬜ |
| M7 | Digital visualization (three.js) | ⬜ |

## How it works

| Layer | Technology |
|---|---|
| Mechanics | 3D-printed (PETG, TPU belts), pallets 70 × 47 mm |
| Controllers | 1 ESP32 for the conveyor, 1 ESP32 for the SRM, C++ / PlatformIO |
| Messaging | MQTT (Mosquitto) |
| WMS | Spring Boot + React UI, PostgreSQL |
| Hosting | Docker Compose on a Raspberry Pi |

## Conventions

### Conveyor elements

| Code | Meaning |
|---|---|
| `OUT` | Outfeed station (SRM sets pallets down) |
| `IN` | Infeed station (SRM picks pallets up) |
| `CVxx` | Conveyor zone |
| `TTxx` | Turntable |

Pallet flow (hairpin next to the aisle, OUT and IN perpendicular to it):

    OUT → CV01 → CV02 → TT01 → TT02 → CV03 → CV04 → IN

### Storage locations

`AA-S-CC-LL` → `01-A-03-02` = aisle 01, side A, column 03, level 02

### State machines

- [Conveyor zone, OUT, IN](docs/conveyor-state-machine.md)
- [Turntable](docs/turntable-state-machine.md)

## MQTT topics
> Draft v0.2. Grows with the project; changes go through pull requests.

All messages are JSON. Timestamps (`ts`) are Unix time in milliseconds.
`{zone}` is one conveyor element: `OUT`, `CV01` … `CV04`, `TT01`, `TT02`, `IN`.

| Topic | From → to | Payload | QoS | Retained |
|---|---|---|---|---|
| `wh/conveyor/{zone}/state` | ESP32 → WMS | `{"state":"HOLDING","ts":…}` | 1 | yes |
| `wh/conveyor/{zone}/error` | ESP32 → WMS | `{"code":"PALLET_LOST","ts":…}` | 1 | no |
| `wh/conveyor/cmd` | WMS → ESP32 | `{"id":42,"cmd":"RESET","zone":"CV01","ts":…}` | 1 | no |
| `wh/conveyor/status` | ESP32 / broker (Last Will) | `"online"` / `"offline"` | 1 | yes |
| `wh/handover/{OUT\|IN}` | SRM ↔ conveyor | `{"msg":"REQUEST","ts":…}` | 1 | no |
| `wh/srm/cmd` | WMS → SRM | `{"id":17,"type":"STORE","from":"IN","to":"01-A-03-02"}` | 1 | no |
| `wh/srm/state` | SRM → WMS | `{"state":"BUSY","order":17,"ts":…}` | 1 | yes |

Error codes: `UNEXPECTED`, `NO_PALLET`, `PALLET_LOST`, `NOT_TAKEN`.
Handover messages: `REQUEST`, `READY`, `BUSY`, `DONE`.

### Rules

- **QoS 1** everywhere: messages are never lost but may arrive twice.
  Commands carry an `id`, so duplicates are ignored.
- **States are retained**, so a restarted WMS immediately knows every zone.
  Errors are not retained, so old errors are not replayed.
- **Last Will:** on connect the ESP32 publishes `online` and registers
  `offline` as its will. If it disappears, the broker publishes `offline`.
- **The conveyor runs on its own.** The WMS decides only where pallets are stored
  and which pallet is retrieved.
- **Tracking:** the WMS owns the pallet IDs (`P01`, `P02` …) and keeps a map
  zone → pallet. The ESP32 only reports states.
- **Every state change is published**, even if it lasts only one scan.

## Conveyor controller pins

| Element | Sensor | Motor | Servo |
|---|---|---|---|
| OUT | 34 | 16 | – |
| CV01 | 35 | 17 | – |
| CV02 | 36 | 18 | – |
| TT01 | 39 | 19 | 33 |
| TT02 | 4 | 23 | 22 |
| CV03 | 13 | 25 | – |
| CV04 | 14 | 26 | – |
| IN | 27 | 32 | – |

Motors run forward only.

## Repository

| Folder | Content |
|---|---|
| `docs/` | State machines and specs |
| `firmware/` | ESP32 code (conveyor, SRM) |
| `wms/` | Backend + web UI |
| `cad/` | Exported parts (STL / STEP) |
| `infrastructure/` | Docker Compose (Mosquitto, WMS, PostgreSQL) |