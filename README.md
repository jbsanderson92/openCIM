# openCIM — 2003–2006 Saab 9-3 (9440) Column Integration Module Protocol & Specification

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

Open-source, clean-room technical specification for the **Column Integration Module (CIM)** on the **2003–2006 Saab 9-3 (9440)** (`SW Rev. 12842079 AA`, Delphi `0400`, Renesas `M16C/6N4`), documented from bench diagnostics and observable dual-bus telemetry. Defines CIM's I-Bus/P-Bus gateway routing tables, optical Steering Angle Sensor (`SAS`) framing, column stalk encoding, VNMF sleep management, and C99 emulation reference.

> [!CAUTION]
> **Safety & Hardware Note:** This specification is provided "as is" without warranty of any kind; use at your own risk. The CIM is the **dual-bus gateway**, **OBD-II (`445`) interface**, and houses one of the two **120 Ω** P-Bus termination resistors as well as the steering-wheel airbag clockspring pass-through and Steering Angle Sensor (`0x130`, consumed by ESP). Disconnect the battery and observe airbag safety procedures before servicing steering column hardware.

---

## Table of Contents

- [1. System Architecture & Node Identity](#1-system-architecture--node-identity)
- [2. MCU Architecture & Memory Map (`12842079 AA`)](#2-mcu-architecture--memory-map-12842079-aa)
- [3. CAN Protocol Specification (TX & RX Matrices)](#3-can-protocol-specification-tx--rx-matrices)
  - [3.1 Gateway & Primary Transmit Matrix (`0x0D05A2`)](#31-gateway--primary-transmit-matrix-0x0d05a2)
  - [3.2 Column, P-Bus & Secondary Transmit Matrix (`0x0D02A4`)](#32-column-p-bus--secondary-transmit-matrix-0x0d02a4)
  - [3.3 Complete Receive Matrix (`0x0D0782`)](#33-complete-receive-matrix-0x0d0782)
- [4. Bit-Level Frame & Signal Definitions](#4-bit-level-frame--signal-definitions)
  - [4.1 `0x130` — Steering Angle Sensor (`SAS`, P-Bus, `DLC = 8`, `20 ms`)](#41-0x130--steering-angle-sensor-sas-p-bus-dlc--8-20-ms)
  - [4.2 `0x2B0` & `0x2F0` — Cruise Control & Sentronic Stalks (P-Bus)](#42-0x2b0--0x2f0--cruise-control--sentronic-stalks-p-bus)
  - [4.3 `0x060`, `0x108` & `0x290` — Master Ignition, Bridged Powertrain & Stalks (I-Bus)](#43-0x060-0x108--0x290--master-ignition-bridged-powertrain--stalks-i-bus)
- [5. Behavioral State Machine & Diagnostics](#5-behavioral-state-machine--diagnostics)
- [6. Platform-Agnostic C99 Reference Implementation](#6-platform-agnostic-c99-reference-implementation)
- [7. Saab 9-3 (9440) Open-Source Ecosystem](#7-saab-9-3-9440-open-source-ecosystem)
- [8. Support, Legal Notice & Disclaimer](#8-support-legal-notice--disclaimer)

---

## 1. System Architecture & Node Identity

The CIM bridges **I-Bus (`33.333 kbps` SWCAN)** and **P-Bus (`500 kbps` High-Speed CAN)**, interfaces directly with the OBD-II Data Link Connector (`445` Pin 1 SWCAN, Pins 6/14 P-Bus), reads the turn/wiper/cruise stalks, horn/audio steering-wheel buttons, and optical Steering Angle Sensor (`SAS`).

| Parameter | Value |
| :--- | :--- |
| **Component Reference** | `703` (CIM) |
| **Harness Bus Pins** | **I-Bus:** `Pin 4` & `Pin 20` (ring ends) + `Pin 19` (to OBD-II Pin 1); **P-Bus:** `Pins 5/6` (to ICM) + `Pins 21/22` (to OBD-II Pins 6/14, internal `120 Ω` terminator) |
| **Supplier / Hardware** | Delphi (`DELPH0400`, rev `28186904 11`) |
| **MCU** | **Renesas M16C/6N4** (16-bit Little-Endian, `256 KB` flash `0xC0000`–`0xFFFFF`, dual hardware CAN) |
| **Software Revision** | **`12842079 AA`** (MY06 Standard All) |
| **VNMF Node ID** | `0x01` (`0x621` heartbeat on I-Bus) |
| **GMLAN Diagnostics** | **P-Bus:** RX **`0x245`** → USDT **`0x645`**, UUDT **`0x545`**; **I-Bus:** RX **`0x241`** → USDT **`0x641`**, UUDT **`0x541`**; Functional **`0x101`** (`FE 01 ...`) |

---

## 2. MCU Architecture & Memory Map (`12842079 AA`)

On the Renesas `M16C/6N4`, 11-bit CAN IDs in descriptor tables are stored as Little-Endian 2-byte mailbox words (`[b0, b1]`):

```text
CAN_ID = ((b[1] & 0x1F) << 6) | (b[0] & 0x3F)
```

| Region | Address Range | Contents |
| :--- | :--- | :--- |
| **Application Flash** | `0x0D0000`–`0x0FBDFF` | Contiguous `179,712 B` M16C/6N4 region |
| **CAN Table 2 (P-Bus)** | `0x0D01E4`–`0x0D033A` | P-Bus TX IDs (`0x0D01E4`: `0x745`, `0x545`, `0x645`, ...) & P-Bus RX IDs (`0x0D02A3`: `0x245`, `0x101`, `0x320`, ...) + LE RAM ptrs (`0x0D0311`) |
| **CAN Table 1 (I-Bus TX)** | `0x0D059D`–`0x0D0616` | Primary I-Bus TX IDs (`0x541`, `0x641`, `0x741`, `0x060`, `0x108`, `0x140`, ...) + DLCs (`0x0D05CE`) + RAM ptrs (`0x0D05E8`) |
| **CAN RX Table (I-Bus)** | `0x0D078B`–`0x0D0836` | I-Bus RX IDs (`0x241`, `0x101`, `0x300`, `0x310`, ...) + DLCs (`0x0D07C9`) |
| **Module Metadata** | `0x0D1DC5`–`0x0D1DEF` | ASCII module identification tags (`CIM`, `DELPH0400`, `28186904 11`) |
| **CAN Driver Callbacks** | `0x0D1F1D`–`0x0D25FF` | Dual 16-entry 32-bit LE channel callbacks (`0x0D1F1D`) + M16C mailbox driver |
| **SAS Byte-Swap Helper** | `0x0D5064`–`0x0D506D` | Shared LE-to-BE 16-bit swapper used by `0x130` (`0x0D53B2`–`0x0D54A0`) |

---

## 3. CAN Protocol Specification (TX & RX Matrices)

### 3.1 Gateway & Primary Transmit Matrix (`0x0D05A2`)

| CAN ID | Bus | DLC | RAM Ptr | Role & Consumers | Example Payload (Hex) |
| :--- | :---: | :---: | :---: | :--- | :--- |
| **`0x060`** | I-Bus | 3 | `0x084C` | **Master Ignition & Battery:** `00 00` Off, `40 00` Key-In, `00 60` On, `00 A0` Run | `00 60 8A` |
| `0x080` | Dual | 8 | `0x080D` | High-priority gateway / powertrain sync | `00 00 00 00 00 00 00 00` |
| **`0x108`** | I-Bus | 6–7 | `0x083D` | **Bridged T8 Powertrain:** `b0[0]` run, `b1:b2` RPM, `b3:b4` km/h×10, `b5[0]` MIL | `01 03 52 00 00 00` |
| **`0x130`** | P-Bus | 8 | `0x0844` | **Steering Angle Sensor (`SAS`):** 15-bit BE angle + 12-bit BE rate (`20 ms`) | `01 00 80 00 10 00 10 00` |
| **`0x140`** | P-Bus / I-Bus | 8 / 5 | `0x0836` | **P-Bus:** Ignition state, mod-4 counter & checksum (`DLC=8`); **I-Bus:** Ign/charging (`DLC=5`) | `C0 03 20 FC E0 00 00 00` |
| **`0x160`** | I-Bus | 4 | `0x0832` | **Bridged A/C Clutch & Cooling Fan Command** (to UEC, REC, SPA, MIU) | `00 00 00 00` |
| **`0x170`** | I-Bus | 3 | `0x083B` | **Bridged Coolant Temp (`b1 = T_C + 40`) & Service Reset Ack (`b2`)** | `00 82 00` |
| `0x1B0` | P-Bus | 3 | `0x082F` | Column / chassis steering status | `00 00 00` |
| `0x210` | I-Bus | 8 | `0x082E` | Bridged ESP/TCS lamp state (`b0[6:5]`), steering controls & LHD/RHD (`b5[7]`) | `00 00 00 00 00 00 00 00` |
| `0x220` | I-Bus | 8 | `0x0826` | Steering-wheel angle & comfort gateway status | `10 00 00 00 00 00 00 00` |
| **`0x2B0`** | P-Bus | 2 | `0x0824` | **Cruise Control Stalk** (`b0[7]` ON/OFF, `b0[6:4]` Set/Res/Cancel enum) | `80 00` |
| `0x410` | I-Bus | 5 | `0x081F` | Vehicle configuration broadcast | `00 00 00 00 00` |
| **`0x541`** | I-Bus | 8 | `0x07F9` | **GMLAN UUDT Diagnostic Stream** (DTCs & DPIDs, replies to `0x241`) | `81 00 00 00 7E 00 00 00` |
| `0x6B0` / `0x710` | Dual | 2 / 8 | `0x081D` | Gateway calibration & extended status frames | `00 00` |

### 3.2 Column, P-Bus & Secondary Transmit Matrix (`0x0D02A4`)

| CAN ID | Bus | DLC | Role & Consumers | Example Payload (Hex) |
| :--- | :---: | :---: | :--- | :--- |
| **`0x100`** | I-Bus | 0 | **SWCAN High-Voltage Wake-Up (`HVWU`)** empty pulse frame | *(empty, DLC 0)* |
| `0x102` | P-Bus | 8 | Powertrain gateway synchronization | `00 00 00 00 00 00 00 00` |
| `0x230` | I-Bus | 1 | Bridged automatic gear display (`P/R/N/D/M` from TCM `0x320` → MIU/ICM2) | `00` |
| **`0x290`** | I-Bus | 5 | **Turn Signal, High-Beam Flash & Wiper/Washer Stalks** | `00 00 00 80 40` |
| `0x2D0` | I-Bus | 4 | Steering-wheel audio / phone button controls | `00 00 00 00` |
| **`0x2F0`** | P-Bus | 4–8 | **Sentronic `+/-` Shift Request (`b0[2:1]`) & Powertrain Stalk Heartbeat** | `2C 50 E0 40` |
| `0x320` | I-Bus | 6 | Key-in / central-lock coordination status | `02 00 00 00 00 00` |
| `0x330` | P-Bus | 1–2 | Bridged ACC `0x400` A/C compressor & fan request (to Trionic 8) | `00` |
| **`0x388`** | P-Bus | 6–8 | **Shifter Gate & Sentronic Mode Status** (to Trionic 8 & TCM) | `00 00 00 80 00 00` |
| **`0x545`** | P-Bus | 8 | **GMLAN UUDT Diagnostic Stream** (P-Bus DTCs & DPIDs, replies to `0x245`) | `81 00 00 00 7E 00 00 00` |
| **`0x621`** | I-Bus | 8 | **VNMF Network Management Heartbeat** — Node `0x01` (`3000 ms`) | `00 00 00 00 00 00 00 00` |
| **`0x641`** | I-Bus | 8 | **GMLAN USDT Diagnostic Response** (I-Bus, replies to `0x241`) | `01 7E 00 00 00 00 00 00` |
| **`0x645`** | P-Bus | 8 | **GMLAN USDT Diagnostic Response** (P-Bus, replies to `0x245`) | `01 7E 00 00 00 00 00 00` |
| **`0x690` / `0x700`** | I-Bus | 8 / 8 | **ASCII Vehicle Identification Number (`VIN`)** chars 2–9 & 10–17 | `53 33 46 44 34 39 59 32` |
| `0x745` | P-Bus | 8 | Extended P-Bus calibration / transport response (`0x0D01E4`) | `00 00 00 00 00 00 00 00` |

### 3.3 Complete Receive Matrix (`0x0D0782`)

| CAN ID | Bus | Source | Role & Signals Consumed |
| :--- | :---: | :--- | :--- |
| **`0x090`** | I-Bus | **ISM** | Ignition Switch Module state *(distinct from `CIM` LIN slave `SCL` & `726 SLM` Shift Lever Module)* |
| **`0x101`** | Dual | Tester | Functional GMLAN diagnostic broadcast (`FE 01 28` Mute, `FE 01 3E` Keep-Alive, `FE 01 20` Resume) |
| **`0x110` / `0x300` / `0x510`** | P-Bus | **Trionic 8** | Engine RPM, torque, fuel raw & coolant temp (bridged to I-Bus `0x108`/`0x170`/`0x535`) |
| **`0x241`** | I-Bus | Tester | **Physical GMLAN Diagnostic Request to CIM (I-Bus)** (ISO-TP; replies on `0x641` / `0x541`) |
| **`0x245`** | P-Bus | Tester | **Physical GMLAN Diagnostic Request to CIM (P-Bus)** (ISO-TP; replies on `0x645` / `0x545`) |
| **`0x280` / `0x380`** | P-Bus | **ESP / ABS** | Wheel speeds (bridged to I-Bus `0x108` km/h×10) & ABS/ESP telltales (`0x091` / `0x210`) |
| **`0x300` / `0x490` / `0x520`** | I-Bus | **BCM** | Exterior lighting, door-ajar/chimes, and master vehicle clock |
| **`0x310`** | I-Bus | **ICM2** | ESP OFF button (`b1[0]` bridged to P-Bus), Service Reset (`b0[0]`), customizations |
| **`0x320`** | P-Bus | **TCM** | Automatic gear state (bridged to I-Bus `0x230`) |
| **`0x340` / `0x350`** | I-Bus | **RLDM / RRDM** | Rear door module lock & window status |
| **`0x400`** | I-Bus | **ACC** | A/C compressor & cooling fan request (bridged to P-Bus `0x330` & I-Bus `0x160`) |

---

## 4. Bit-Level Frame & Signal Definitions

### 4.1 `0x130` — Steering Angle Sensor (`SAS`, P-Bus, `DLC = 8`, `20 ms`)

Decoded from `0x0D53B2`–`0x0D54A0` and `0x0E1B54`–`0x0E1CC2`. Uses Big-Endian sensor words with dedicated validity bits (no rolling checksum):

| Byte(s) | RAM | Field | Bit-Level Encoding |
| :---: | :---: | :--- | :--- |
| **0** | `0x0844` | `SAS_StatusFlags` | Calibration & fault flags (`0x80`, `0x40`, `0x20`, `0x10`, `0x01`; `0x01` = calibrated/OK) |
| **1** | `0x0845` | `SAS_ModeFlags` | Secondary status bits (`0xC0`, `0x20`, `0x10`) |
| **2–3** | `0x0846` | **`SteeringAngle`** | `b2[7]` (`0x80`) = valid; `((b2 & 0x7F) << 8) \| b3` = 15-bit Big-Endian angle |
| **4–5** | `0x0848` | **`SteeringRate`** | `b4[4]` (`0x10`) = valid; `((b4 & 0x0F) << 8) \| b5` = 12-bit Big-Endian angular velocity |
| **6–7** | `0x084A` | `SteeringRef` | `b6[4]` (`0x10`) = valid; `((b6 & 0x0F) << 8) \| b7` = 12-bit Big-Endian reference |

### 4.2 `0x2B0` & `0x2F0` — Cruise Control & Sentronic Stalks (P-Bus)

- **`0x2B0` (`DLC = 2`, decoded at `0x0EDA05`–`0x0EDB0C`):**
  - `b0[7]` (`0x80`): Cruise Master `ON/OFF` switch.
  - `b0[6:4]` (`0x70`): 3-bit stalk action enum (`IDLE`, `SET/+`, `RES/-`, `CANCEL`).
  - `b1[5:4]` (`0x30`): Auxiliary 2-bit column switch status.
- **`0x2F0` (`DLC = 4`–`8`):** `b0[2]` (`0x04`) and `b0[1]` (`0x02`) carry mutually exclusive Sentronic `+/-` paddle/shifter pulses; `b2` toggles `0xE0` ↔ `0xE1` every ~`10 s`.

### 4.3 `0x060`, `0x108` & `0x290` — Master Ignition, Bridged Powertrain & Stalks (I-Bus)

- **`0x060` (`DLC = 3`):** `b0:b1` = `00 00` (Off/Sleep), `40 00` (Key-In), `00 20` (Lock/Acc), `00 60` (Ign ON), `00 A0` (Engine Running/Crank); `b2` = battery voltage (`0x8A` ≈ `13.8V`).
- **`0x108` (`DLC = 6`):** `b0[0]` = engine running (`1`), `b1:b2` = 16-bit BE RPM, `b3:b4` = 16-bit BE vehicle speed (`km/h × 10`), `b5[0]` = Check Engine (`MIL`).
- **`0x290` (`DLC = 5`):** `b0`/`b1` = wiper/washer/flash-to-pass switches; `b3` = rheostat/ambient; `b4[6]` (`0x40`) = Left turn stalk, `b4[7]` (`0x80`) = Right turn stalk.

---

## 5. Behavioral State Machine & Diagnostics

- **Bus Wake, VNMF (`0x621`) & Sleep Lifecycle:** On wake (key insertion, remote unlock, or door open), CIM sends HVWU (`0x100`), activates `0x621` (`01 ...` then `00 ...` every `3000 ms`), and broadcasts `0x060`.
- **Sleep:** On key removal and settle, CIM sets `0x060` to `00 00` and halts `0x621` so all I-Bus modules enter sleep within **8 seconds**.
- **GMLAN Diagnostics (I-Bus `0x241` → `0x641` / `0x541`; P-Bus `0x245` → `0x645` / `0x545`):** Responds to `0xA9` (`ReadDTC`, `03 A9 81 10`) on `0x541` (I-Bus) / `0x545` (P-Bus) with `81 00 00 00 7E` when fault-free and honors functional `0x101` (`FE 01 28` / `FE 01 20`) bus silence commands.

---

## 6. Platform-Agnostic C99 Reference Implementation

```c
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    bool     ign_on;
    bool     engine_running;
    bool     comm_muted;
    uint8_t  ctr_140;
    uint32_t last_20ms;
    uint32_t last_100ms;
    uint32_t last_500ms;
    uint32_t last_3000ms;

    /* Column & Stalk Inputs */
    bool     left_turn;
    bool     right_turn;
    uint8_t  wiper_mode;
    bool     cruise_on;
    uint8_t  cruise_cmd; /* 0..7 */

    /* SAS (0x130) */
    uint16_t sas_angle_15bit;
    uint16_t sas_rate_12bit;
    uint16_t sas_ref_12bit;
    bool     sas_valid;

    /* Bridged P-Bus Telemetry */
    uint16_t engine_rpm;
    uint16_t speed_kmh_x10;
    int16_t  coolant_c;
} opencim_t;

extern void ibus_tx(uint16_t id, const uint8_t *data, uint8_t dlc);
extern void pbus_tx(uint16_t id, const uint8_t *data, uint8_t dlc);

static inline void opencim_on_ibus_rx(opencim_t *c, uint16_t id,
                                      const uint8_t *d, uint8_t dlc) {
    if (id == 0x101u && dlc >= 3u && d[0] == 0xFEu && (d[1] & 0xF0u) == 0x00u) {
        if (d[2] == 0x28u) c->comm_muted = true;
        if (d[2] == 0x20u) c->comm_muted = false;
    } else if (id == 0x241u && dlc >= 2u && (d[0] & 0xF0u) == 0x00u) {
        if (d[1] == 0x3Eu) {
            const uint8_t tp[8] = { 0x01u, 0x7Eu, 0, 0, 0, 0, 0, 0 };
            ibus_tx(0x641u, tp, 8u);
        } else if (d[1] == 0xA9u) {
            const uint8_t no_dtcs[5] = { 0x81u, 0x00u, 0x00u, 0x00u, 0x7Eu };
            ibus_tx(0x541u, no_dtcs, 5u);
        }
    }
}

static inline void opencim_on_pbus_rx(opencim_t *c, uint16_t id,
                                      const uint8_t *d, uint8_t dlc) {
    if (id == 0x101u && dlc >= 3u && d[0] == 0xFEu && (d[1] & 0xF0u) == 0x00u) {
        if (d[2] == 0x28u) c->comm_muted = true;
        if (d[2] == 0x20u) c->comm_muted = false;
    } else if (id == 0x245u && dlc >= 2u && (d[0] & 0xF0u) == 0x00u) {
        if (d[1] == 0x3Eu) {
            const uint8_t tp[8] = { 0x01u, 0x7Eu, 0, 0, 0, 0, 0, 0 };
            pbus_tx(0x645u, tp, 8u);
        } else if (d[1] == 0xA9u) {
            const uint8_t no_dtcs[5] = { 0x81u, 0x00u, 0x00u, 0x00u, 0x7Eu };
            pbus_tx(0x545u, no_dtcs, 5u);
        }
    } else if (id == 0x110u && dlc >= 3u) {
        c->engine_rpm = (uint16_t)((d[1] << 8) | d[2]);
    } else if (id == 0x510u && dlc >= 2u) {
        c->coolant_c = (int16_t)d[1] - 40;
    }
}

static inline void opencim_tick(opencim_t *c, uint32_t now_ms) {
    if (c->comm_muted) return;

    /* 1. 20 ms P-Bus loop: SAS (0x130) & Ignition Status Rolling Frame (0x140) */
    if (c->ign_on && (now_ms - c->last_20ms) >= 20u) {
        uint8_t f130[8] = {
            0x01u, 0x00u,
            (uint8_t)((c->sas_valid ? 0x80u : 0x00u) | ((c->sas_angle_15bit >> 8) & 0x7Fu)),
            (uint8_t)(c->sas_angle_15bit & 0xFFu),
            (uint8_t)((c->sas_valid ? 0x10u : 0x00u) | ((c->sas_rate_12bit  >> 8) & 0x0Fu)),
            (uint8_t)(c->sas_rate_12bit  & 0xFFu),
            (uint8_t)((c->sas_valid ? 0x10u : 0x00u) | ((c->sas_ref_12bit   >> 8) & 0x0Fu)),
            (uint8_t)(c->sas_ref_12bit   & 0xFFu)
        };
        pbus_tx(0x130u, f130, 8u);

        uint8_t ctr = c->ctr_140++ & 0x03u;
        uint8_t f140_p[8] = { (uint8_t)(0xC0u | ctr), 0x03u, 0x20u, 0xFCu, (uint8_t)(0xE0u - ctr), 0, 0, 0 };
        pbus_tx(0x140u, f140_p, 8u);
        c->last_20ms = now_ms;
    }

    /* 2. 100 ms Gateway loop: Bridged 0x108, Stalks 0x290, Cruise 0x2B0 */
    if (c->ign_on && (now_ms - c->last_100ms) >= 100u) {
        uint8_t f108[6] = {
            (uint8_t)(c->engine_running ? 0x01u : 0x00u),
            (uint8_t)(c->engine_rpm >> 8),    (uint8_t)(c->engine_rpm & 0xFFu),
            (uint8_t)(c->speed_kmh_x10 >> 8), (uint8_t)(c->speed_kmh_x10 & 0xFFu),
            0x00u
        };
        ibus_tx(0x108u, f108, 6u);

        uint8_t stalk = (uint8_t)((c->left_turn ? 0x40u : 0x00u) | (c->right_turn ? 0x80u : 0x00u));
        uint8_t f290[5] = { 0x00u, c->wiper_mode, 0x00u, 0x80u, stalk };
        ibus_tx(0x290u, f290, 5u);

        uint8_t f2b0[2] = { (uint8_t)((c->cruise_on ? 0x80u : 0x00u) | ((c->cruise_cmd & 0x07u) << 4)), 0x00u };
        pbus_tx(0x2B0u, f2b0, 2u);
        c->last_100ms = now_ms;
    }

    /* 3. 500 ms I-Bus Ignition & Coolant loop (0x060, 0x170) */
    if ((now_ms - c->last_500ms) >= 500u) {
        uint8_t f060[3] = { 0x00u, c->ign_on ? (c->engine_running ? 0xA0u : 0x60u) : 0x00u, 0x8Au };
        ibus_tx(0x060u, f060, 3u);
        if (c->ign_on) {
            uint8_t f170[3] = { 0x00u, (uint8_t)(c->coolant_c + 40), 0x00u };
            ibus_tx(0x170u, f170, 3u);
        }
        c->last_500ms = now_ms;
    }

    /* 4. 3000 ms VNMF Node 0x01 Heartbeat (0x621) */
    if (c->ign_on && (now_ms - c->last_3000ms) >= 3000u) {
        const uint8_t vnmf[8] = {0};
        ibus_tx(0x621u, vnmf, 8u);
        c->last_3000ms = now_ms;
    }
}
```

---

## 7. Saab 9-3 (9440) Open-Source Ecosystem

This specification is part of the **openLAN93ng** clean-room vehicle network documentation suite:

| Repository | Target Module / Tool | Bus(es) | Focus |
| :--- | :--- | :---: | :--- |
| **[`openLAN93ng`](https://github.com/jbsanderson92/openLAN93ng)** | **Master Vehicle Network & DIY Guide** | P + I + O + HPD | Topology, complete CAN ID directory & clean-room analysis / memory-map guide |
| **[`openICM2`](https://github.com/jbsanderson92/openICM2)** | Infotainment Control Module 2 (`12782531 AA`) | P + I + O + HPD | Dual-bus gateway, `SID-HPD` UART protocol & Virtual O-Bus emulation |
| **[`openCIM`](https://github.com/jbsanderson92/openCIM)** | Column Integration Module (`12842079 AA`) | P + I | *(This repository)* P↔I gateway, `SAS` (`0x130`), stalks (`0x290`/`0x2B0`/`0x2F0`) & ignition (`0x060`) |
| **[`openECU`](https://github.com/jbsanderson92/openECU)** | Trionic 8 ECM (`55569581`) | P-Bus | Dual-`MC68332` architecture, powertrain telemetry & GMLAN diagnostics |
| **[`openTCM`](https://github.com/jbsanderson92/openTCM)** | Aisin `AW55-50SN` TCM (`55560822 AA`) | P-Bus | `SH7055` CAN tables, Sentronic `+/-` shifting & manual-swap emulation |
| **[`openBCM`](https://github.com/jbsanderson92/openBCM)** | Body Control Module (`12779988 AA`) | I-Bus | Exterior lights (`0x300`), blink master (`0x211`), chimes (`0x490`) & RTC (`0x520`) |
| **[`openMIU`](https://github.com/jbsanderson92/openMIU)** | Main Instrument Unit (`12763132 AA`) | I-Bus | Cluster gauges, odometer (`0x450`), telltales & `openmiu.h` reference |
| **[`openUEC`](https://github.com/jbsanderson92/openEUC)** | Underhood Electrical Center (`12783250 BE`) | I-Bus | Front lights (`0x370`), 4-stage `78K0` output pipeline & underhood relays |
| **[`openREC`](https://github.com/jbsanderson92/openREC)** | Rear Electrical Center (`12772126 AE`) | I-Bus | Rear lamps/brake (`0x380`), `PROFET` PWM banks & `0xAE` CPID bitmaps |
| **[`openACC`](https://github.com/jbsanderson92/openACC)** | Automatic Climate Control (`12758248 CA`) | I-Bus | Climate requests (`0x400`) & 63-entry `0xAE` CPID table |
| **[`openDDM`](https://github.com/jbsanderson92/openDDM)** | Driver Door Module (`12772005 BA`) | I-Bus | Master door switches (`0x320`), LHD/RHD adaptation & `CPID 0x01` window control |
| **[`openPDM`](https://github.com/jbsanderson92/openPDM)** | Passenger Door Module (`12772004 BA`) | I-Bus | Passenger door (`0x330`), curb-tilt mirror & `CPID 0x01` window control |
| **[`Saab93miuPCemu`](https://github.com/jbsanderson92/Saab93miuPCemu)** | Standalone MIU Sim-Rig Controller | I-Bus | `ESP32-S3` + `TH8056` `SWCAN` bench wiring, Arduino `TWAI` & SimHub/Python |

---

## 8. Support, Legal Notice & Disclaimer

If you find this specification useful and want to fuel more 3AM clean-room builds, consider donating via PayPal:

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

### Legal Notice & Trademark Disclaimer
- **Independent Clean-Room Interoperability Specification:** Created solely for vehicle diagnostics, repair, education, bench testing, and aftermarket hardware interoperability (consistent with lawful interoperability analysis principles such as 17 U.S.C. § 1201(f) and right-to-repair).
- **No OEM Assets Distributed:** No OEM firmware images, calibration archives, copyrighted code, or proprietary diagnostic software tools are hosted, distributed, or linked in this repository.
- **Security Exclusion:** Anti-theft, vehicle security, key-authentication, and access-control protocols are intentionally excluded from this documentation.
- **Trademarks:** `Saab`, `General Motors`, `GMLAN`, `Tech 2`, `Trionic`, `Aisin`, `Valeo`, `Delphi`, `Freescale`/`NXP`, `Renesas`, `NEC`, `Motorola`, `ESP32`, and all referenced part numbers are trademarks or property of their respective owners and are used nominatively solely for compatibility identification. This project is independent and not affiliated with or endorsed by any manufacturer.
- **Warranty & Safety Disclaimer:** Provided strictly **"AS IS"** without warranty of any kind, express or implied. Users are solely responsible for verifying vehicle wiring, bus termination, fusing, safety interlocks, emissions compliance, lighting/odometer regulations, and off-road or bench validation before operation. Always verify wiring and steering-angle calibration before testing on a vehicle.
