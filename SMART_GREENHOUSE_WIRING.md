## Smart Greenhouse – Wiring Diagram (ROBO ESP32)

This file summarizes only the **wiring** for quick reference. It matches the pins used in `smart_greenhouse.ino`.

---

### 1. Pin Mapping Summary

#### 1.1 Sensors (Exact ROBO ESP32 Grove Ports)

| Function              | Module / Pin       | ROBO ESP32 Connector      | ESP32 GPIO | Notes                                        |
|-----------------------|--------------------|---------------------------|-----------:|----------------------------------------------|
| Temperature & Humidity| DHT11 `VCC`       | `GROVE 1` – `3V3` pin     |     —      | 3.3 V supply                                 |
|                       | DHT11 `GND`       | `GROVE 1` – `GND` pin     |     —      | Common ground                                |
|                       | DHT11 `DATA`      | `GROVE 1` – signal pin    |       17   | Defined as `DHTPIN` in code (`GPIO17`)       |
| Soil Moisture (Analog)| Sensor `VCC`      | `GROVE 7` – `3V3` or `5V` |     —      | Check sensor rating; use 3V3 if unsure       |
|                       | Sensor `GND`      | `GROVE 7` – `GND`         |     —      | Common ground                                |
|                       | Sensor `A0`       | `GROVE 7` – signal pin    |       36   | Defined as `SOIL_PIN` (`GPIO36`, ADC1_0)     |

#### 1.2 Actuators – Fan & Pump via ROBO ESP32 Motor Ports (No Relay)

**Fan** and **water pump** use the ROBO ESP32 **built-in motor driver**. Connect them directly to the **MOTOR 2** and **MOTOR 1** screw terminals. **No relay module or black power board needed**; the board is powered by USB, LiPo, or VIN (3.6–6 V).

| Actuator  | ROBO ESP32 connector | GPIO (code)        | Notes |
|-----------|----------------------|--------------------|-------|
| **Fan**   | **MOTOR 2** terminals (M2A, M2B) | D14 (M2A), D27 (M2B) | Fan + to M2A, Fan − to M2B (or swap for reverse). |
| **Pump**  | **MOTOR 1** terminals (M1A, M1B) | D12 (M1A), D13 (M1B) | Pump + to M1A, Pump − to M1B (or swap for reverse). |
| **NeoPixel Status Light** | On-board | D15 | Controlled by Blynk (V12/V6). No external wiring needed. |

**Motor terminal reference (from ROBO ESP32 datasheet):**

- **MOTOR 1:** M1A = D12, M1B = D13  
- **MOTOR 2:** M2A = D14, M2B = D27  

Voltage at the motor terminals = your board power (USB 5V, or LiPo/VIN 3.6–6 V). Keep fan and pump within **1 A continuous per channel** (see datasheet).

---

### 2. Soil Moisture Sensor Detail

Typical analog soil moisture sensor (3-pin or 4-pin type with `A0`):

- `VCC` → `3V3` or `5V` (check your module).
- `GND` → `GND`.
- `A0` → `GPIO 34` (SOIL_PIN).

The raw ADC reading is used in software to determine **wet vs dry**. You will calibrate the `SOIL_DRY_THRESHOLD` in code.

---

### 4. Fan & Pump – Direct to Motor Terminals (No Relay)

- **Fan:** Connect fan wires to **MOTOR 2** screw terminals: one wire to **M2A**, other to **M2B**. Polarity sets direction; swap if you want the opposite direction.
- **Pump:** Connect pump wires to **MOTOR 1** screw terminals: one wire to **M1A**, other to **M1B**. Same as above for direction.
- **Power:** ROBO ESP32 is powered by USB, LiPo, or VIN (3.6–6 V). Motor voltage = that same supply. No separate power board needed for fan/pump if they are small (≤ 1 A per channel).
- **NeoPixel status light:** on-board RGB LEDs on `D15`. No external wiring needed (controlled by Blynk).

---

### 5. Example Text Block Diagram

- **Sensors**  
  - DHT11 → Grove 1 → `GPIO 17`  
  - Soil Moisture (A0) → Grove 7 → `GPIO 36`  

- **Actuators**  
  - Fan → **MOTOR 2** (M2A = D14, M2B = D27)  
  - Pump → **MOTOR 1** (M1A = D12, M1B = D13)  
  - NeoPixel status light → `D15` (on-board)

- **Power**  
  - ROBO ESP32 powered by USB, LiPo, or VIN (3.6–6 V). Fan and pump get power from the same board via motor driver. No relay or external power board required.

---

### 6. Cross-Check with Code

Make sure your **physical wiring** matches these define statements in `smart_greenhouse.ino`:

```cpp
#define DHTPIN  17
#define SOIL_PIN  36
#define FAN_PIN_A  14   // Motor 2 M2A
#define FAN_PIN_B  27   // Motor 2 M2B
#define PUMP_PIN_A 12   // Motor 1 M1A
#define PUMP_PIN_B 13   // Motor 1 M1B
```

If you change any physical pin, update the corresponding `#define` so that sensors and actuators behave correctly.

---

### 7. Mapping to ROBO ESP32 Connectors (Using Board Labels)

The ROBO ESP32 PCB has **printed GPIO labels** next to each GROVE / header. To wire easily without thinking about raw pin numbers:

- **Step 1 – Find the right GPIO on the silk-screen.**  
  Look for text like `D34`, `D23`, `D18`, `D19`, `D15` printed beside the GROVE ports or pin headers.
- **Step 2 – Plug sensors/actuators into the GROVE whose pins include that GPIO.**

Suggested mapping (adjust if your board revision differs, always follow the printed labels):

- **DHT11 (GPIO 23)**  
  - Use any GROVE or header where one of the signal pins is labeled **`D23`**.  
  - Connect: `VCC` → GROVE `3V3`, `GND` → GROVE `GND`, `DATA` → GROVE pin labeled `D23`.

- **Soil Moisture (GPIO 34)**  
  - Use the GROVE / side header where a signal pin is labeled **`D34`** (often on the right side “GPIO STATUS” or a GROVE marked `D34 / D35`).  
  - Connect analog output `A0` → pin labeled `D34`, and power to `3V3` + `GND`.

- **Fan (Motor 2)** and **Pump (Motor 1)**  
  - Connect fan to **MOTOR 2** screw terminals (M2A, M2B); pump to **MOTOR 1** (M1A, M1B). No relay.  
- **NeoPixel Light (D15)**  
  - On-board only; no extra GPIO connection required.

> If in doubt: always trust the **GPIO number silkscreen** on your ROBO ESP32. Pick the GROVE whose printed label matches the GPIO used in the code, and plug the signal wire there.

---

### 8. Black Power Supply Board – Wiring Diagram *(optional, not used with motor ports)*

If you use the **ROBO ESP32 motor ports** for fan and pump (Section 1.2), you **do not need** the black power board—the board is powered by USB, LiPo, or VIN and drives the motors directly.

If you later use a **relay module** instead of motor ports, this section shows how to connect the **black breadboard power supply module** (7–10 V input, 5 V / 3.3 V output) to the relay and loads.

#### 8.1 Board layout (what to use)

```
                    BLACK POWER SUPPLY BOARD
    ┌─────────────────────────────────────────────────────────┐
    │  [7-10V]     DC IN (barrel jack)     [Power switch]     │
    │   screw         ◉ plug adapter            [LED]         │
    │  terminal                                               │
    │                                                         │
    │   [5V]  [OFF]  [3.3V]  ← jumper: set to 5V (top row)    │
    │     ●     ●       ●    ← output pins: 5V, GND           │
    │                                                         │
    │   [5V]  [OFF]  [3.3V]  ← jumper: set to 5V (bottom row) │
    │     ●     ●       ●    ← output pins: 5V, GND           │
    │                                                         │
    │   GND   3.3V   3.3V    ← fixed 3.3V / GND row (optional)│
    │                                                         │
    │                              [ USB-A port ]  ← 5V out   │
    └─────────────────────────────────────────────────────────┘
```

- **Input:** Plug the **5 V adapter** (barrel plug) into **DC IN**. If your adapter is 5 V, it still works; the board may show 7–10 V as recommended input but often accepts 5 V on the barrel jack.
- **Jumpers:** Set **both** yellow jumpers to **5V** so the two output rows provide 5 V and GND.
- **Use:** 5 V and GND from the **pin rows** or from the **screw terminal** (if present) to power the relay and loads.

#### 8.2 Connection table (black board → other parts)

| From (Black Board) | To | Wire / note |
|--------------------|----|-------------|
| **5V** (any 5V pin or screw +) | Relay module **VCC** | Red or + wire |
| **GND** (any GND pin or screw −) | Relay module **GND** | Black or − wire |
| **5V** | Relay **COM1** (fan) | Fan gets 5V via relay |
| **5V** | Relay **COM2** (pump) | Pump gets 5V via relay |
| **GND** | ROBO ESP32 **GND** (any GND pin) | **Common ground – required** |
| **GND** | Fan **negative** terminal | Fan return |
| **GND** | Pump **negative** terminal | Pump return |

Relay **NO1** → fan **positive**; **NO2** → pump **positive**. So 5 V flows: Black board 5V → COM1/COM2 → (when relay on) NO1/NO2 → fan+/pump+ → fan−/pump− → Black board GND.

#### 8.3 Full system sketch (power board in the loop)

```
     [5V 2A AC/DC adapter]
              │
              ▼
     ┌────────────────────┐
     │  BLACK POWER BOARD │
     │  DC IN ◉  5V  GND  │
     └────┬───────┬───┬───┘
          │       │   │
     ┌────┴───┐   │   └──────────────┐
     │        │   │                  │
     ▼        ▼   ▼                  ▼
  Relay     COM1  COM2          ROBO ESP32
  VCC ──────┼─────┼──── 5V       GND (common)
  GND ──────┼─────┼───────────── GND
            │     │
         [NO1] [NO2]
            │     │
         Fan+   Pump+
            │     │
         Fan-   Pump-  ──────────► GND (black board)
  IN1 ← D18 (SERVO 3)   from ROBO ESP32
  IN2 ← D19 (SERVO 4)   from ROBO ESP32
```

#### 8.4 Checklist

1. Adapter plugged into **DC IN**; power switch **ON**; green LED on.
2. Both voltage jumpers set to **5V**.
3. Black board **5V** → relay **VCC**; black board **GND** → relay **GND**.
4. Black board **5V** → **COM1** and **COM2**; **NO1** → fan +; **NO2** → pump +; fan − and pump − → black board **GND**.
5. One wire: black board **GND** → ROBO ESP32 **GND** (common ground).

