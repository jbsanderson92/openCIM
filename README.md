# openCIM — 2003–2011 Saab 9-3 (9440) Column Integration Module Protocol & Specification

<p>
  <a href="https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD"><img src="https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white" alt="Donate via PayPal" /></a>
  <a href="#table-of-contents"><img src="https://img.shields.io/badge/Docs-Table_of_Contents-1f6feb?style=for-the-badge" alt="Table of Contents" /></a>
  <a href="include/open_cim.h"><img src="https://img.shields.io/badge/C99_Header-open__cim.h-238636?style=for-the-badge" alt="C99 Reference Header" /></a>
  <a href="images/ng93_bus_architecture.jpg"><img src="https://img.shields.io/badge/Bus_Diagram-Click_to_Zoom-8957e5?style=for-the-badge" alt="Zoomable Bus Architecture Diagram" /></a>
  <a href="https://github.com/jbsanderson92/openLAN93ng"><img src="https://img.shields.io/badge/Suite-27_Open_Specs-30363d?style=for-the-badge" alt="openLAN93ng 27-Repo Suite" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-d29922?style=for-the-badge" alt="MIT License" /></a>
</p>

> ### A Quick Note From My Workbench
>
> Hey everyone — if you've ever chased a weird electrical gremlin on a 2003–2011 Saab 9-3, stared at a dead module wishing these networks weren't locked inside a black box, or wanted to build your own hardware for this platform, you already know why I started mapping all of this out. Every bitfield, memory table, pinout, and C99 header across these 27 `open*` repositories came out of hundreds of late nights and 3 AM sessions in the garage and at the bench—probing harnesses, logging CAN frames one switch press at a time, and buying spare modules from salvage yards so the Saab community never loses these cars to undocumented electronics.
>
> Everything here is 100% free and open-source—no paywalls, no gatekeeping, just the real numbers. If these specs saved your weekend, helped you rescue a car, or gave your own build a head start, please consider tossing a few bucks into the tip jar below. It goes straight toward coffee, spare bench modules, test leads, and keeping more 3 AM Saab projects coming. Seriously—thank you for reading, tinkering, and helping keep these cars on the road.
>
> [![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

---

Open-source, clean-room technical specification for the **Column Integration Module (`CIM`)** on the **2003–2011 Saab 9-3 (`9440`)** (`SW Rev. 12842079 AA`, Delphi `DELPH0400`, Renesas `M16C/6N4` + `93LC66A` Microwire NVM). Defines CIM's P-Bus ↔ I-Bus gateway routing tables, `0x130` Steering Angle Sensor (`SAS`), column stalk & ignition master broadcasts, `M16C` 3-bank `CRC-16/MCRF4XX` flash integrity (`0x0D0000..0x0FBDFF`), `$23` `ReadMemoryByAddress` 4-byte echoed-address framing, `93LC66A` (`512 × 8`) 16-block / 24-copy redundant EEPROM structural architecture, high-level vehicle marriage coordination, and all `36` verified `$1A` DIDs, `3` `$AE` CPIDs, and `4` `$3B` configurations.

> [!CAUTION]
> **Safety & Hardware Note:** This specification is provided "as is" without warranty of any kind; use at your own risk. The CIM is the **dual-bus gateway**, **OBD-II (`445`) interface**, and houses one of the two **120 Ω** P-Bus termination resistors as well as the steering-wheel airbag clockspring pass-through and Steering Angle Sensor (`0x130`, consumed by ESP). Disconnect the battery and observe airbag safety procedures before servicing steering column hardware.

---

## Vehicle Network Architecture Diagram (Click to Blow Up / Zoom)

<p align="center">
  <a href="images/ng93_bus_architecture.jpg">
    <img src="images/ng93_bus_architecture.jpg" alt="Saab 9-3 (9440) Complete P-Bus, I-Bus, and O-Bus Vehicle Network Architecture Diagram" width="100%" />
  </a>
  <br />
  <sub><b>Saab 9-3 (9440) Master Vehicle Bus Architecture (<code>P-BUS</code> · <code>I-BUS</code> · <code>O-BUS</code>)</b> — <a href="images/ng93_bus_architecture.jpg"><b>Click the diagram (or click here) to open the full-resolution zoomable view</b></a></sub>
</p>

---

## Table of Contents

- [Vehicle Network Architecture Diagram (Click to Blow Up / Zoom)](#vehicle-network-architecture-diagram-click-to-blow-up--zoom)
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
  - [5.1 `M16C/6N4` 3-Bank Application `CRC-16/MCRF4XX` & SPS Flash Map (`12842079 AA`)](#51-m16c6n4-3-bank-application-crc-16mcrf4xx--sps-flash-map-12842079-aa)
  - [5.2 `93LC66A` (`512 × 8`) Microwire EEPROM Structural Architecture](#52-93lc66a-512--8-microwire-eeprom-structural-architecture)
  - [5.3 High-Level Vehicle Marriage Coordination Overview](#53-high-level-vehicle-marriage-coordination-overview)
  - [5.4 Verified `$1A` Live-Data & Identification DIDs (`36` Entries — `0x241` I-Bus & `0x245` P-Bus)](#54-verified-1a-live-data--identification-dids-36-entries--0x241-i-bus--0x245-p-bus)
  - [5.5 Verified `$AE` (`DeviceControl`) CPIDs (`3` Entries)](#55-verified-ae-devicecontrol-cpids-3-entries)
  - [5.6 Verified `$3B` (`THALIS`) Column & Chassis Configurations (`4` Entries)](#56-verified-3b-thalis-column--chassis-configurations-4-entries)
- [6. Platform-Agnostic C99 Reference Implementation (`CRC-16/MCRF4XX` & Gateway)](#6-platform-agnostic-c99-reference-implementation-crc-16mcrf4xx--gateway)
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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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
| **`0x690` / `0x700`** | I-Bus | 8 / 8 | **ASCII Vehicle Identification Number (`VIN`)** chars 2–9 & 10–17 | `53 33 46 48 34 39 59 30` |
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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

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

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 5. Behavioral State Machine & Diagnostics

- **Bus Wake, VNMF (`0x621`) & Sleep Lifecycle:** On wake (key insertion, remote unlock, or door open), CIM sends HVWU (`0x100`), activates `0x621` (`01 ...` then `00 ...` every `3000 ms`), and broadcasts `0x060`.
- **Sleep:** On key removal and settle, CIM sets `0x060` to `00 00` and halts `0x621` so all I-Bus modules enter sleep within **8 seconds**.
- **GMLAN Diagnostics (I-Bus `0x241` → `0x641` / `0x541`; P-Bus `0x245` → `0x645` / `0x545`):** Responds to `0xA9` (`ReadDTC`, `03 A9 81 10`) on `0x541` (I-Bus) / `0x545` (P-Bus) with `81 00 00 00 7E` when fault-free and honors functional `0x101` (`FE 01 28` / `FE 01 20`) bus silence commands.

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

### 5.1 `M16C/6N4` 3-Bank Application `CRC-16/MCRF4XX` & SPS Flash Map (`12842079 AA`)

| SPS Package | Part Number | Bus & CAN IDs (`TX` / `RX`) | Diag Addr | Protocol | Chunk (B) | `$27` Algo ID | Segments (Order: Role @ Base, Size) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| `CIM_12842079AA_SPS` | **`12842079AA`** | `P-BUS` (`0x245` / `0x645`) | `0x41` | `HCS12_GBF_STREAM` | `256` | **`0x0365`** | `M0` utility (`542 B`); `M2` driver @ `0x0C0000` (`867 B`); `M1` app @ `0x0D0000` (`179712 B`) |

- **3-Bank Internal Application Checksum (`0x0D0000`–`0x0FBDFF`, `179,712 B` = `0x2BE00`):**
  The first `6` bytes of application flash at `0x0D0000`–`0x0D0005` store three Big-Endian 16-bit **`CRC-16/MCRF4XX`** words (reflected polynomial `0x8408` of `0x1021`, `init = 0xFFFF`, `xorout = 0x0000`) validated by the resident `0x0FC000` bootloader on every reset:
  - **Bank 1 CRC (`0x0D0000..0x0D0001` = `0x5CE8`):** Covers `0x0D0006`–`0x0DFFFF` (`65,530 B`).
  - **Bank 2 CRC (`0x0D0002..0x0D0003` = `0xF4EC`):** Covers `0x0E0000`–`0x0EFFFF` (`65,536 B`).
  - **Bank 3 CRC (`0x0D0004..0x0D0005` = `0x5294`):** Covers `0x0F0000`–`0x0FBDFF` (`48,640 B`).
- **GMLAN `$23` (`ReadMemoryByAddress`) 4-Byte Echoed-Address Framing:**
  - Request (`6 B` PDU): `[0x23, A2, A1, A0, 0x00, Len]` (`16 B` = `0x10` recommended safe chunk; single-burst ceiling `27 B` = `0x1B` on P-Bus `0x245`).
  - Response: Prepends a **4-byte echoed-address header** `[0x63, A2, A1, A0, Data[0..Len-1]]` before payload bytes.

### 5.2 `93LC66A` (`512 × 8`) Microwire EEPROM Structural Architecture

The `CIM` stores persistent vehicle configuration, calibration, and diagnostic counters in an external **`93LC66A` `4-Kbit` (`512 × 8` = `512-byte`)** serial Microwire EEPROM managed by an Wear-Resilient Dual-Copy Block Manager in `M16C` firmware:

1. **Chip Organization & `x8` vs. `x16` Word-Swap Awareness:**
   - On the `CIM` PCB, the `93LC66A` `ORG` pin selects **`x8` byte organization (`512 × 8`)** (`0x000`–`0x1FF`). Bench programmers configured in `16-bit` (`256 × 16`) Microwire mode transpose adjacent `even`/`odd` bytes across every 16-bit word; structural `CRC-16/MCRF4XX` verification must operate on canonical `x8` byte order.
2. **16-Block Logical Descriptor Table (`0x0D1CB3`–`0x0D1D92`) Across 24 Physical Copies:**
   - Firmware indexes `16` logical NVM blocks (`Block 0`..`Block 15`) through a descriptor table at **`0x0D1CB3`–`0x0D1D92`** mapping **`24` physical EEPROM slices** (`8` single-copy blocks + `8` dual-redundant `Copy A` / `Copy B` blocks spanning `0x01B`–`0x1F9`).
   - Whenever a dual-copy block is updated, firmware writes and verifies `Copy A` before updating `Copy B`; on boot, if `Copy A`'s trailer CRC fails, firmware automatically falls back to `Copy B` and heals the corrupted slice.
3. **Per-Copy `CRC-16/MCRF4XX` Integrity Trailer (`0x0D5FEF`):**
   - Every physical block copy concludes with a **2-byte Little-Endian `CRC-16/MCRF4XX`** word computed by routine **`0x0D5FEF`** (`poly = 0x8408` reflected `0x1021`, `init = 0xFFFF`, `xorout = 0x0000`) over that copy's stored payload bytes.
4. **High-Level Logical Block Domains & Firmware Obfuscation Notice:**
   - Logical blocks partition **System / VIN Identification** (e.g. placeholder `YS3FH49Y061000000`), **Steering Angle Sensor (`SAS`) Zero-Point & Gain Calibration**, **Hardware / Software Part & Calibration Metadata**, **Rolling Event & Fault Counters**, **Chassis Variant Coding Flags (`$3B`)**, and **Married Module Presence Masks**.
   - *Security Note:* Security-sensitive immobilizer and authentication blocks are stored obfuscated by firmware in NVM. Memory extraction methods, unmasking keys, key/credential decoding, and unauthorized module re-initialization procedures are intentionally omitted from this specification.

### 5.3 High-Level Vehicle Marriage Coordination Overview

As the `9440` immobilizer and body/powertrain gateway coordinator, `CIM` supervises power-on authorization handshake frames on P-Bus (`Trionic 8` / Diesel `ECM`) and I-Bus (`MIU`, `ISM`, `SCL`, `BCM`) during `KL15` ignition wake before enabling starter cranking (`0x140`). Legitimate module replacement (`Add` / `Remove`) is performed through authorized `TIS2000` / `GlobalTIS` Security Access (`SAS`) diagnostic workflows (`$27` opaque ID `0x0365`).

### 5.4 Verified `$1A` Live-Data & Identification DIDs (`36` Entries — `0x241` I-Bus & `0x245` P-Bus)

| Service | DID / PID | Parameter Name | Byte.Bit | Width (b) | Sign | Scaling / Decode | Unit |
| :---: | :---: | :--- | :---: | :---: | :---: | :--- | :---: |
| `0x1A` | **`0x90`** | Vehicle Identification Number (VIN) | `0.0` | `136` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x97`** | System Name / Engine Type | `0.0` | `128` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0xC1`** | Hardware Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xCB`** | End Model Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xC2`** | Software Module Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xCC`** | Base Model Part Number | `0.0` | `32` | `U` | `part_num` | — |
| `0x1A` | **`0xDB`** | Calibration Alpha Code | `0.0` | `16` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x99`** | Programming Date | `0.0` | `32` | `U` | `bcd_date` | — |
| `0x1A` | **`0x98`** | Repair Shop / Tester Serial | `0.0` | `80` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0x9A`** | Diagnostic Data / State | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0xB0`** | ECU GMLAN Diagnostic Address | `0.0` | `8` | `U` | `hex` | — |
| `0x1A` | **`0x12`** | CIM Variant Configuration ($12) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0x44`** | Programmed Transponder Key Table ($44) | `0.0` | `176` | `U` | `hex` | — |
| `0x1A` | **`0x45`** | Programmed Remote Control Table ($45) | `0.0` | `160` | `U` | `hex` | — |
| `0x1A` | **`0x4A`** | Configured ECU Mask A ($4A) | `0.0` | `8` | `U` | `hex` | — |
| `0x1A` | **`0x4B`** | Configured ECU Mask B ($4B) | `0.0` | `8` | `U` | `hex` | — |
| `0x1A` | **`0x4C`** | Configured ECU Mask C ($4C) | `0.0` | `8` | `U` | `hex` | — |
| `0x1A` | **`0x10`** | CIM Immobilizer Status ($10) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0x11`** | CIM Steering Lock Status ($11) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0x3F`** | CIM Steering Angle Cal Status ($3F) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0x40`** | CIM Security State Block ($40) | `0.0` | `32` | `U` | `hex` | — |
| `0x1A` | **`0x48`** | CIM Column Stalk Config ($48) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0x50`** | CIM Immobilizer Sync Data ($50) | `0.0` | `32` | `U` | `hex` | — |
| `0x1A` | **`0x54`** | CIM Transponder Slot Status ($54) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0x57`** | CIM Remote Fob Slot Status ($57) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0x7A`** | CIM Hardware Variant ($7A) | `0.0` | `24` | `U` | `hex` | — |
| `0x1A` | **`0x7B`** | CIM Calibration Block ($7B) | `0.0` | `32` | `U` | `hex` | — |
| `0x1A` | **`0x7C`** | CIM Bootloader Version ($7C) | `0.0` | `32` | `U` | `hex` | — |
| `0x1A` | **`0x7D`** | CIM Variant Code ($7D) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0xD2`** | CIM Secondary SW Version ($D2) | `0.0` | `16` | `U` | `hex` | — |
| `0x1A` | **`0x12`** | CIM Remote Control Frequency ($12) | `1.5` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x12`** | CIM Model Year ($12) | `1.2` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x12`** | CIM Market ($12) | `0.2` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x12`** | CIM Telephone ($12) | `1.6` | `1` | `U` | `enum` | — |
| `0x1A` | **`0x92`** | ECU Supplier Code ($92) | `0.0` | `72` | `U` | ASCII / Hex string | — |
| `0x1A` | **`0xB2`** | ECU Manufacturing Data ($B2) | `0.0` | `40` | `U` | `hex` | — |

### 5.5 Verified `$AE` (`DeviceControl`) CPIDs (`3` Entries)

| CPID | Actuator / Control Function | `param_len` | Activate Bytes | Release Bytes | Session | `$27` Gate | `0x3E` Keep-Alive |
| :---: | :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **`0x01`** | CIM Ignition Switch Key Lock Solenoid | `1` | `0x01` | `0x00` | `0x10:0x02` | No | `2000 ms` |
| **`0x03`** | CIM Ignition Switch Halo Illumination | `1` | `0x02` | `0x00` | `0x10:0x02` | **Yes** | `2000 ms` |
| **`0x04`** | CIM Steering Angle Sensor Zero Calibrate | `1` | `0x01` | `0x00` | `0x10:0x02` | No | `2000 ms` |

### 5.6 Verified `$3B` (`THALIS`) Column & Chassis Configurations (`4` Entries)

| DID | Len (B) | Byte | Mask (`Shift`) | Configuration Parameter | Encoded Option Values | Session | `$27` Gate |
| :---: | :---: | :---: | :---: | :--- | :--- | :---: | :---: |
| **`0x12`** | `2` | `1` | `0x20` (`>>5`) | CIM Remote Control Frequency | `0x00` = 433,92 MHZ / 315 MHZ Short distance, `0x20` = 315 MHZ Long distance | `0x10:0x02` | No |
| **`0x12`** | `2` | `1` | `0x04` (`>>2`) | CIM Model Year | `0x00` = 2003, `0x04` = 2004 | `0x10:0x02` | No |
| **`0x12`** | `2` | `0` | `0x04` (`>>2`) | CIM Market | `0x00` = ME / EU, `0x04` = AU / GB | `0x10:0x02` | No |
| **`0x12`** | `2` | `1` | `0x40` (`>>6`) | CIM Telephone | `0x00` = Prepared without Microphone / OnStar, `0x40` = Prepared with Microphone | `0x10:0x02` | No |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 6. Platform-Agnostic C99 Reference Implementation (`CRC-16/MCRF4XX` & Gateway)

See also [`include/open_cim.h`](include/open_cim.h) for the standalone C99 header including `crc16_mcrf4xx()`.

```c
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Verified CIM 12842079 AA CRC-16/MCRF4XX (0x0D5FEF: reflected poly 0x8408, init 0xFFFF).
 * Used for both the 3-bank M16C flash header (BE) and 93LC66A per-block trailers (LE). */
static inline uint16_t cim_crc16_mcrf4xx(const uint8_t *data, size_t len) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0u; i < len; ++i) {
        crc ^= (uint16_t)data[i];
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            if ((crc & 0x0001u) != 0u) {
                crc = (uint16_t)((crc >> 1) ^ 0x8408u);
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

static inline bool cim_verify_93lc66_copy_le(const uint8_t *copy_bytes, size_t payload_len) {
    const uint16_t calc = cim_crc16_mcrf4xx(copy_bytes, payload_len);
    const uint16_t stored_le = (uint16_t)((uint16_t)copy_bytes[payload_len] |
                                          ((uint16_t)copy_bytes[payload_len + 1u] << 8));
    return calc == stored_le;
}

/* Build safe 16-byte GMLAN $23 ReadMemoryByAddress request (4-byte echoed header [63 A2 A1 A0 ...]) */
static inline void cim_build_rmba23_req(uint8_t can_sf[8], uint32_t addr24, uint8_t len_max_16) {
    if (len_max_16 > 16u) len_max_16 = 16u;
    can_sf[0] = 0x06u;
    can_sf[1] = 0x23u;
    can_sf[2] = (uint8_t)((addr24 >> 16) & 0xFFu);
    can_sf[3] = (uint8_t)((addr24 >> 8) & 0xFFu);
    can_sf[4] = (uint8_t)(addr24 & 0xFFu);
    can_sf[5] = 0x00u;
    can_sf[6] = len_max_16;
    can_sf[7] = 0x00u;
}
```

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 7. Saab 9-3 (9440) Open-Source Ecosystem

This specification is part of the **openLAN93ng** clean-room vehicle network documentation suite (27 public repositories):

| Repository | Target Module / Specification | Bus(es) | Focus |
| :--- | :--- | :---: | :--- |
| **[`openLAN93ng`](https://github.com/jbsanderson92/openLAN93ng)** | Master Vehicle Network & Diagnostic Guide | P + I + O + HPD | Topology, Tech 2 / CANdi architecture, GMLAN timing, `$27` flow & full CAN signal matrix |
| **[`openICM2`](https://github.com/jbsanderson92/openICM2)** | Infotainment Control Module 2 (`12782531 AA`) | P + I + O + HPD | Dual-bus gateway, `0x310` customization, `0x535` fuel & Virtual O-Bus coexistence |
| **[`openSID`](https://github.com/jbsanderson92/openSID)** | Saab Information Display (`SID` / `SID-HPD`) | I-Bus + HPD | Pre-MOST `0x241` I-Bus SID & `115.2 kbps` differential UART `SID-HPD` display protocol |
| **[`openCIM`](https://github.com/jbsanderson92/openCIM)** | Column Integration Module (`12842079 AA`) | P + I | *(This repository)* P/I gateway, `M16C` 3-bank CRC, `93LC66A` NVM architecture, SAS `0x130` & stalks |
| **[`openECU`](https://github.com/jbsanderson92/openECU)** | Trionic 8 Engine Control Module (`55569581`) | P-Bus | Dual-`MC68332` T8 telemetry, `0x301` boost, `$23` SRAM / Mode `$01` polling & `$AE` CPIDs |
| **[`openTCM`](https://github.com/jbsanderson92/openTCM)** | Aisin `AW55-50SN` / `AF40` TCM (`55560822 AA`) | P-Bus | `SH7055` 512 KB map, `0x070000` shift/TCC calibration spec, `0x020B60` checksum & Module-03 flash |
| **[`openTCS`](https://github.com/jbsanderson92/openTCS)** | ABS / TCS / ESP Stability Module (`0x243`) | P-Bus | `0x280` wheel speeds, `0x380`/`0x091` brake/ESP telemetry & `0x210`/`0x310` ESP-OFF handshake |
| **[`openEHPS`](https://github.com/jbsanderson92/openEHPS)** | Electro-Hydraulic Power Steering (`0x244`) | P-Bus | Vehicle-speed & steering-angle pump current/RPM regulation & 15 `$1A` DIDs |
| **[`openAHL`](https://github.com/jbsanderson92/openAHL)** | Automatic Headlamp Leveling / AFL (`0x249`) | P-Bus | Bi-Xenon axle height & steering swivel telemetry, `CPID 0x01` (`0x0102` release) & `$3B` coding |
| **[`openRDCM`](https://github.com/jbsanderson92/openRDCM)** | Haldex XWD Rear Diff & `SCM` (`0x24F` / `0x7E3`) | P-Bus | XWD clutch / eLSD hydraulic pressure telemetry, 17+17 `$1A` DIDs & `$3B` coding |
| **[`openBCM`](https://github.com/jbsanderson92/openBCM)** | Body Control Module (`12779988 AA`) | I + P | Exterior lamps `0x300`, blink master `0x211`, RTC `0x520`, active-low `0xFF` `$AE` release & 20 `$3B` |
| **[`openMIU`](https://github.com/jbsanderson92/openMIU)** | Main Instrument Unit (`12763132 AA`) | I-Bus | Cluster gauges, odometer `0x450`, `0x535` `2.6 mL/tick` fuel integration, 8 `$AE` & 67 `$3B` |
| **[`openUEC`](https://github.com/jbsanderson92/openEUC)** | Underhood Electrical Center (`12783250 BE`) | I-Bus | Front lamps `0x370`, 4-stage `78K0` output pipeline, 20 `$AE` (`$AE F0` reset) & 13 `$3B` |
| **[`openREC`](https://github.com/jbsanderson92/openREC)** | Rear Electrical Center (`12772126 AE`) | I-Bus | Rear lamps/brake `0x380`, `PROFET` PWM banks, 22 `$AE` (`$AE F0` reset) & 4 `$3B` |
| **[`openACC`](https://github.com/jbsanderson92/openACC)** | Automatic Climate Control (`12758248 CA`) | I-Bus | `0x310` `DLC=7` getters, auto heated-seat engine (`0x070` SRS), `0x400`/`0x545` & 63-entry `$AE` table |
| **[`openDDM`](https://github.com/jbsanderson92/openDDM)** | Driver Door Module (`12772005 BA`) | I-Bus | Master window/mirror/lock arbitration `0x320`, 30 `$1A` DIDs, 15 `$AE` CPIDs & SPS map |
| **[`openPDM`](https://github.com/jbsanderson92/openPDM)** | Passenger Door Module (`12772004 BA`) | I-Bus | Passenger window/curb-mirror/lock status `0x330`, 30 `$1A` DIDs, 15 `$AE` CPIDs & SPS map |
| **[`openRDM`](https://github.com/jbsanderson92/openRDM)** | Rear Left & Right Door Modules (`0x24A` / `0x24B`) | I-Bus | `RLDM` (`0x340`) & `RRDM` (`0x350`) anti-pinch window/lock nodes, 31/30 DIDs & 6 `$AE` CPIDs |
| **[`openDSM`](https://github.com/jbsanderson92/openDSM)** | Driver & Passenger Seat Modules (`0x244` / `0x25A`) | I-Bus | Memory/power seat hall positioning, `AC3=0x20` 2-byte `$34` SPS quirk & 10 `$AE` motor CPIDs |
| **[`openSPA`](https://github.com/jbsanderson92/openSPA)** | Saab Parking Assistance (`12782474 AA`) | I-Bus | HCS12 `rd34_size=0`/`td36_sub=0x00` GBF stream, `0x500`/`0x183` distance/chime & `$AE` actuators |
| **[`openACM`](https://github.com/jbsanderson92/openACM)** | Airbag / Sensing & Diagnostic Module (`0x257`) | I-Bus | `0x070` SRS telltale & `b0[5]` passenger occupancy, 36 squib/sensor DIDs & 52 `$3B` `THALIS` configs |
| **[`openSRM`](https://github.com/jbsanderson92/openSRM)** | Sunroof Module (`12755983 EA`, `0x24D`) | I-Bus | `0x470` roof position/comfort-close broadcast, 28 `$1A` DIDs, 5 `$AE` CPIDs & HCS12 SPS map |
| **[`openSTC`](https://github.com/jbsanderson92/openSTC)** | Convertible Soft-Top Controller (`0x24E`) | I-Bus | Hydraulic pump/tonneau/bow latch state machine, 20 `$1A` DIDs, 2 `$AE` CPIDs & 7 `$3B` configs |
| **[`openTPMM`](https://github.com/jbsanderson92/openTPMM)** | Tire Pressure Monitoring Module (`0x25F`) | I-Bus | `0x530` 4-corner RF sensor ID/pressure/temp/battery telemetry, 24 `$1A` DIDs & 9 `$3B` placard configs |
| **[`openSLM`](https://github.com/jbsanderson92/openSLM)** | Shift Lock / Selector Lever Module (`0x25C`) | I-Bus | `0x230` PRNDM & Sentronic `M`/`+`/`-` gate broadcast, key/shift-lock solenoids & 2 `$AE` CPIDs |
| **[`openEHU`](https://github.com/jbsanderson92/openEHU)** | Entertainment Head Unit & Telematics (`0x258`+) | I-Bus + O-Bus | MY07+ `EHU` (`0x258`), `UHP` (`0x259`), `SDAR` (`0x253`), `OnStar` (`0x24D`/`0x25D`) & MOST coexistence |
| **[`openAHM`](https://github.com/jbsanderson92/openAHM)** | Additional / Parking Heater Module (`0x25E`) | I-Bus | Fuel-fired combustion fan/glow-pin/metering-pump/coolant-pump telemetry, ACC wake & 15 `$1A` DIDs |

<p align="right"><sub><a href="#table-of-contents">↑ Back to Table of Contents</a></sub></p>

---

## 8. Support, Legal Notice & Disclaimer

If you find this specification useful and want to fuel more 3AM clean-room builds, consider donating via PayPal:

[![Donate via PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD)

### Legal Notice & Trademark Disclaimer
- **License:** Released under the **[MIT License](LICENSE)** — free to use, study, modify, and redistribute with attribution.
- **Independent Clean-Room Interoperability Specification:** Created solely for vehicle diagnostics, repair, education, bench testing, and aftermarket hardware interoperability (consistent with lawful interoperability analysis principles such as 17 U.S.C. § 1201(f) and right-to-repair).
- **No OEM Assets Distributed:** No OEM firmware images, calibration archives, copyrighted code, or proprietary diagnostic software tools are hosted, distributed, or linked in this repository.
- **Security Exclusion:** Anti-theft, vehicle security, key-authentication, seed-to-key algorithms, and immobilizer access-control secrets are intentionally excluded from this documentation.
- **Trademarks:** `Saab`, `General Motors`, `GMLAN`, `Tech 2`, `TIS2000`, `GlobalTIS`, `Trionic`, `Aisin`, `Haldex`, `Valeo`, `Delphi`, `Bosch`, `Lear`, `Continental`, `Hella`, `Webasto`, `Eberspächer`, `Freescale`/`NXP`, `Renesas`, `NEC`, `Motorola`, and all referenced part numbers are trademarks or property of their respective owners and are used nominatively solely for compatibility identification. This project is independent and not affiliated with or endorsed by any manufacturer.
- **Warranty & Safety Disclaimer:** Provided strictly **"AS IS"** without warranty of any kind, express or implied. Users are solely responsible for verifying vehicle wiring, bus termination, fusing, safety interlocks, emissions compliance, lighting/restraint/brake regulations, and off-road or bench validation before operation. Always verify wiring and steering-angle calibration before testing on a vehicle.
