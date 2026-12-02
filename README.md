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

## Repository

| Folder | Content |
|---|---|
| `firmware/` | ESP32 code |
| `wms/` | Backend + web UI |
| `infrastructure/` | Docker Compose (Mosquitto, WMS, PostgreSQL) |