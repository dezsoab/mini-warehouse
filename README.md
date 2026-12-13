# Mini Warehouse

A model of an automated pallet warehouse: conveyors, a stacker crane (SRM) and my own
warehouse management system (WMS).

- Pallets are built at about **1:17** (Euro pallet → 70 × 47 × 13 mm).
- The rack is a shortened section: **8 columns × 5 levels × 2 sides = 80 slots**.
- Pallets travel long side first and are stored short side facing the aisle.

![Pallet flow CV02 → TT01 → TT02 → CV03](docs/images/turntable-flow.gif)

*Turntable corner, CAD concept: CV02 → TT01 → TT02 → CV03.*

All hardware and code built by Dezső Binder.

## Status

| Milestone | Goal | Status |
|---|---|---|
| M0 | Repo, Mosquitto, dev environment, state machine specs | ✅ |
| M1 | One conveyor zone: pallet stops at the sensor (mechanics done, full cycle test open) | ⏳ |
| M2 | ESP32 ↔ MQTT ↔ WMS: states in the database, pallet IDs | ⬜ |
| M3 | Full conveyor line: 6 zones + 2 turntables, accumulation (turntable parts modelled, not printed) | ⏳ |
| M4 | WMS logic + UI: orders, dispatcher, rack view, simulator | ⬜ |
| M5 | Stacker crane (SRM): fork, lift, travel, homing | ⬜ |
| M6 | Full warehouse: store / retrieve by click, relocation, recovery | ⬜ |
| M7 | Digital visualization (three.js) | ⬜ |

## How it works

| Layer | Technology |
|---|---|
| Mechanics | 3D-printed: PETG parts, TPU belts and feet |
| Controllers | 1 ESP32 for the conveyor, 1 ESP32 for the SRM, C++ / PlatformIO |
| Messaging | MQTT (Mosquitto) |
| WMS | Spring Boot + React UI, PostgreSQL |
| Hosting | Docker Compose on a Raspberry Pi |

## Mechanics

### Conveyor zone

Every zone is the same module with its own motor and sensor.

| Dimension | Value |
|---|---|
| Zone length | 100 mm |
| Drum spacing | 78 mm |
| Width between the side walls | 54 mm |
| Belt | TPU, 50 mm wide, 1 mm thick |
| Belt height above the wall base | 60 mm |
| Side guide above the belt | 4 mm |

Zones are joined from below with plug-in TPU feet. They also keep the line from sliding.

### Turntable

![Both turntables turning between CV02 and CV03](docs/images/turntable-parts.gif)

- The servo stands directly under the centre and turns the table by 90°.
- A fixed ring around the servo carries the weight.
- Both turntables share one base plate, so their distance is always exact.
- CV02 and CV03 plug into the base plate with the same TPU feet that join the zones.
- The table walls click into the turning plate.
- Motor and sensor wires hang in a loose loop, so the table can turn.
- All conveyors stand 25 mm taller than first planned, to make room for the servos.

| Dimension | Value |
|---|---|
| Base plate | 190 × 95.5 × 3 mm |
| Distance TT01 ↔ TT02 (centres) | 112 mm |
| Distance turntable ↔ conveyor zone (centres) | 107.5 mm |
| Smallest gap while turning | about 3 mm |
| Belt height above the floor | 62 mm |

Modelled, not printed yet. Open: the servo mount, until the real servo is measured.

### Stacker crane (concept)

![Crane storing a pallet](docs/images/srm-concept.gif)

*The crane takes a pallet from OUT and stores it in column 3, level 4.*

- Travels on one rail, pulled by a toothed belt.
- A threaded rod lifts the carriage.
- The fork has two stages and reaches into the racks on both sides.
- Each pallet rests on two beams.

| Dimension | Value |
|---|---|
| Aisle width | 84 mm |
| Column spacing | 60 mm |
| Level spacing | 60 mm |
| Fork reach | 79 mm to each side |

## Electronics

| Part | Use |
|---|---|
| ESP32 dev board | Conveyor controller |
| N20 gear motor, 3–6 V, 145 rpm | One per zone and turntable (8) |
| L9110S dual driver | Two motors each (4) |
| TCRT5000 IR sensor | One per zone and turntable (8), runs on 3.3 V |
| Miuzei MF90 servo, 180° | One per turntable (2) |
| 5 V USB-C supply | Motors, servos and ESP32; a converter makes 3.3 V for the sensors |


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
| `docs/` | State machines, specs and images |
| `firmware/` | ESP32 code (conveyor, SRM) |
| `wms/` | Backend + web UI |
| `cad/` | SolidCraft models (`.sc`) and exported parts (STEP / 3MF) |
| `infrastructure/` | Docker Compose (Mosquitto, WMS, PostgreSQL) |
