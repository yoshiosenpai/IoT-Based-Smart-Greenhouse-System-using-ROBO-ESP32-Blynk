## IoT-Based Smart Greenhouse with ROBO ESP32 & Blynk (Arduino IDE)

### 1. Project Overview

**Objective**: Build a smart greenhouse that **monitors and controls temperature, humidity, soil moisture, and light automatically** using:

- **Controller**: ROBO ESP32 (NodeMCU ESP32 based) \[[Robo ESP32 product page](https://my.cytron.io/p-robo-esp32?r=1)\]
- **Sensors**:
  - `DHT11` – temperature & humidity
  - `Soil moisture sensor` – soil wet/dry level
- **Actuators**:
  - `Fan` – cools the greenhouse
  - `Water pump` – irrigates plants
  - **NeoPixel status light** (on-board D15) – indicates light ON/OFF (not a grow light)
- **IoT Platform**: Blynk IoT (new Blynk, template-based)
- **IDE**: Arduino IDE

The system sends real-time sensor data to the Blynk mobile app and **automatically turns ON/OFF** the fan and pump based on thresholds. You can also **override manually** (including the NeoPixel light state) from your phone.

---

### 2. Hardware and Components

- 1 × ROBO ESP32 board (with NodeMCU ESP32 plugged in)
- 1 × DHT11 temperature & humidity sensor (3-pin or module)
- 1 × Soil moisture sensor (analog output type)
- *(Optional / if you still want automatic lighting)* LDR + 10kΩ resistor (voltage divider)
- 1 × 5V (or appropriate) DC fan
- 1 × Small 5V (or 6–12V) DC water pump
- 3 × Relay modules or MOSFET/transistor driver circuits (for fan, pump; only if you do not use motor ports)
- External power supply (e.g., 5V–6V) for motors and lights as required
- Jumper wires, breadboard or screw terminals
- Tubing for water pump, mini greenhouse frame/box

> **Safety**: If you use **AC mains** powered devices, you must use **proper relay modules, fuses, and insulation**. For FYP level, it is safer to use low-voltage DC (5–12V) actuators.

---

### 3. ROBO ESP32 Pin Assignments (Used in Code)

These GPIOs are defined in `smart_greenhouse.ino`:

- **DHT11**: `GPIO 23`
- **Soil moisture (analog)**: `GPIO 34` (ADC1)
- **Fan control**: `GPIO 18`
- **Pump control**: `GPIO 19`
- **NeoPixel light (indicator)**: `GPIO 15` (on-board, controlled by Blynk)

You may adjust according to the ROBO ESP32 Grove / terminal labeling as long as:

- DHT data → any free digital pin with 3.3V and GND
- Soil sensor analog out → ADC pin (`34`, `35`, `32`, `33`, etc.)
- (LDR removed in this version; optional automatic lighting can be added back later)
- Fan, Pump, Light → digital output pins connected to relay/MOSFET inputs

---

### 4. Wiring Guide

#### 4.1. DHT11 Sensor

- DHT11 `VCC` → `3V3` on ROBO ESP32
- DHT11 `GND` → `GND`
- DHT11 `DATA` → `GPIO 23`
  - If your module requires, add a **10kΩ pull-up** from DATA to 3.3V (many modules already include this).

#### 4.2. Soil Moisture Sensor (Analog Type)

- Sensor `VCC` → `3V3` or `5V` (check sensor; most work with 3.3–5V)
- Sensor `GND` → `GND`
- Sensor `A0` (analog output) → `GPIO 34` (SOIL_PIN)

> Note: Some analog soil sensors are **corrosive in wet soil** over time. For FYP demo, this is acceptable; for long term use, consider capacitive type.

#### 4.3. Fan and Water Pump + NeoPixel Light (on-board)

Fan and pump use the ESP32 motor/driver outputs, and the “Light” is the on-board NeoPixel indicator (GPIO15 / D15).

- Use a **relay module** or **logic-level MOSFET** or **NPN transistor** driver.
- Example (for each):
  - ESP32 GPIO (e.g., 18, 19) → Relay / MOSFET `IN` pin
  - Relay/MOSFET `VCC` → 5V (or appropriate)
  - Relay/MOSFET `GND` → GND (common ground with ESP32)
  - Load (fan/pump) connected through relay contacts or MOSFET as per its datasheet

Make sure:

- **Motor/pump supply** is from external power (LiPo or VIN 3.6–6V on ROBO ESP32 as per Cytron docs \[[Robo ESP32 product page](https://my.cytron.io/p-robo-esp32?r=1)\])
- **Common ground** between ROBO ESP32 and external power
- Add **flyback diode** across DC motor / pump terminals if using transistors.

---

### 5. Blynk IoT Setup (New Blynk)

1. **Install Blynk app** on your smartphone (Android/iOS) or use **Blynk Web Console** (developer.blynk.io).
2. **Create a Blynk account** and log in.
3. Tap **"+"** → create a **New Template**:
   - Template Name: `Smart Greenhouse` (or `Smart Green House`)
   - Hardware: `ESP32`
   - Connection: `WiFi`
4. After template is created, note down **Template ID**, **Template Name**, and **Auth Token** (from Device Info).

---

#### 5.1 Blynk Datastream Setup

Datastreams define what data the device and app send to each other. Create them in your **Template** before adding widgets.

**Where to add datastreams**

- **Mobile:** Open your Template → **Datastreams** (or **Settings** → **Datastreams**).
- **Web:** developer.blynk.io → your Template → **Datastreams** tab → **+ Add datastream**.

Add the following datastreams. **Virtual Pin** must match the code (`V0`–`V2`, `V4`–`V6`, `V10`–`V12`, and `V20`).

---

**Sensor datastreams (device → app, read-only in app)**

| Virtual Pin | Name           | Data Type | Min | Max | Unit / Suffix | Description                    |
|-------------|----------------|-----------|-----|-----|----------------|---------------------------------|
| **V0**      | Temperature    | Double    | -40 | 80  | °C             | DHT11 temperature               |
| **V1**      | Humidity       | Double    | 0   | 100 | %              | DHT11 humidity                  |
| **V2**      | Soil Moisture  | Integer   | 0   | 4095| —              | Soil sensor raw ADC (or use % )  |

- **Direction:** *Read* (device writes, app only reads).
- For **V2** you can use **Integer** with min 0, max 4095 (ESP32 ADC 12-bit). Optionally add a second datastream later for “soil %” if you map raw to 0–100 in code.

---

**Motor / actuator state datastreams (device → app, for indicators)**

| Virtual Pin | Name         | Data Type | Min | Max | Description        |
|-------------|--------------|-----------|-----|-----|--------------------|
| **V4**      | Fan State    | Integer   | 0   | 1   | 0 = OFF, 1 = ON    |
| **V5**      | Pump State   | Integer   | 0   | 1   | 0 = OFF, 1 = ON    |
| **V6**      | NeoPixel Light State  | Integer   | 0   | 1   | 0 = OFF, 1 = ON    |

- **Direction:** *Read* (ESP32 writes state; app shows LED/label).

---

**Manual control datastreams (app → device)**

| Virtual Pin | Name          | Data Type | Min | Max | Description                          |
|-------------|---------------|-----------|-----|-----|--------------------------------------|
| **V10**     | Fan Manual    | Integer   | 0   | 2   | 0 = Auto, 1 = Force ON, 2 = Force OFF|
| **V11**     | Pump Manual   | Integer   | 0   | 2   | Same as above                        |
| **V12**     | Light Manual  | Integer   | 0   | 2   | Same as above                        |
| **V20**     | NeoPixel Enable| Integer   | 0   | 1   | 0 = OFF, 1 = ON                     |

- **Direction:** *Write* (app sends value; device reads in `BLYNK_WRITE(V10)` etc.).

---

**Quick checklist**

- [ ] All 10 datastreams created (V0–V2, V4–V6, V10–V12, V20).
- [ ] Sensor pins V0–V2: type and range match (Double for V0/V1, Integer for V2).
- [ ] State pins V4–V6: Integer 0–1, Read.
- [ ] Control pins V10–V12: Integer 0–2, Write.

---

#### 5.2 Dashboard widgets (after datastreams)

In the **Dashboard** (or **Web Dashboard**) for this template:

1. **Sensors – value display**
   - Add **Super Chart** or **Labeled Value** (or **Value Display**), then **assign datastream**:
     - V0 → Temperature (°C)
     - V1 → Humidity (%)
     - V2 → Soil Moisture

2. **Motor states – indicators**
   - Add **LED** or **Label** widgets, assign datastream:
     - V4 → Fan State
     - V5 → Pump State
     - V6 → NeoPixel Light State

3. **Manual override – controls**
   - Add **Segmented Switch** or **Menu** (or **Button** with values 0, 1, 2), assign datastream:
     - V10 → Fan Manual (0 = Auto, 1 = ON, 2 = OFF)
     - V11 → Pump Manual
     - V12 → NeoPixel Light Manual

4. In the **Template “Device Info”** page, copy **Template ID**, **Template Name**, and **Auth Token** into your code (`BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, `BLYNK_AUTH_TOKEN`).

---

### 6. Arduino IDE Setup

1. **Install ESP32 Board Support**:
   - In Arduino IDE, go to `File` → `Preferences`.
   - In “Additional Boards Manager URLs”, add:  
     `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
   - Go to `Tools` → `Board` → `Boards Manager`, search `esp32`, install **"esp32" by Espressif Systems**.
2. **Select Board and Port**:
   - Board: `NodeMCU-32S` or another ESP32 Dev Module matching your ROBO ESP32 NodeMCU.
   - Select the correct `COM` port under `Tools` → `Port`.
3. **Install Libraries** (via Library Manager):
   - `Blynk` (search "Blynk" – **Blynk by Volodymyr Shymanskyy** for new Blynk)
   - `DHT sensor library` (by Adafruit)
   - `Adafruit Unified Sensor` (dependency for DHT)
4. Place the file `smart_greenhouse.ino` in your Arduino project folder and open it.
5. Edit these in the code:
   - `BLYNK_TEMPLATE_ID`
   - `BLYNK_TEMPLATE_NAME`
   - `BLYNK_AUTH_TOKEN`
   - `ssid` and `pass` for your WiFi.

---

### 7. Code Description (High-Level)

The main logic is in `smart_greenhouse.ino`:

- **Reads sensors** every 2 seconds:
  - `DHT11` → temperature and humidity
  - `analogRead(SOIL_PIN)` → soil moisture
- **Sends values to Blynk** via virtual pins `V0–V2`.
- **Automatic control** (when not in manual mode):
  - If `temperature ≥ TEMP_MAX` → **fan ON**, else OFF.
  - If `soilRaw ≥ SOIL_DRY_THRESHOLD` → **pump ON**, else OFF.

- *(Optional)* **On-board NeoPixel status (D15)**:
  - Lights up the 2 on-board RGB LEDs to show the current active actuator:
    - NeoPixel light ON → warm white
    - Pump ON → blue
    - Fan ON → cyan
  - This is only an indicator; it is **not bright enough** for plant growth lighting.
- **Manual override** via Blynk:
  - Virtual pins `V10`, `V11`, `V12` receive modes:
    - `0` → Auto mode, use automatic rules.
    - `1` → Manual ON.
    - `2` → Manual OFF.
- Actuator states are written to:
  - `V4` (fan)
  - `V5` (pump)
  - `V6` (NeoPixel light)

Threshold constants at the top of the code:

- `TEMP_MAX` – maximum comfortable temperature
- `SOIL_DRY_THRESHOLD` – raw ADC value **above which** soil is considered dry → **pump turns ON**. If the pump runs too often (e.g. even when soil is wet), **raise** this value so the pump only runs when the sensor really reads dry.
- `PUMP_SPEED` – 0–255; lower = slower pump. Use ~80–150 for gentler watering; 255 = full speed.

You will need to **calibrate these** based on your sensors (see below).

---

### 8. Step-by-Step Build Instructions

1. **Prepare Hardware**
   - Mount the ROBO ESP32 in your greenhouse box.
   - Fix the DHT11 at a location with good air circulation (not touching walls).
   - Insert the soil moisture probe into the pot/soil near the plant roots.
   - Mount the fan and pump securely (NeoPixel is on-board; no extra wiring).
2. **Do Wiring**
   - Wire all sensors and actuators to ROBO ESP32 as per the **Wiring Guide** above.
   - Double-check **power polarity** and **grounds**.
3. **Set Up Blynk Template**
   - Create template, add widgets, assign virtual pins as in **Section 5**.
4. **Configure and Upload Code**
   - Open `smart_greenhouse.ino` in Arduino IDE.
   - Insert your:
     - `BLYNK_TEMPLATE_ID`
     - `BLYNK_TEMPLATE_NAME`
     - `BLYNK_AUTH_TOKEN`
     - WiFi `ssid` and `pass`.
   - Select correct board and COM port.
   - Click **Upload**.
5. **Test Connectivity**
   - Open Serial Monitor at `115200` baud.
   - Check that ESP32 connects to WiFi and Blynk.
   - In the Blynk app, you should see live readings.
6. **Calibrate Sensors & Thresholds**
   - Note down:
     - Soil sensor raw value when soil is **wet** and **dry**.
   - Update:
     - `SOIL_DRY_THRESHOLD` somewhere between wet and dry values.
   - Adjust `TEMP_MAX` according to plant needs.
   - Re-upload code.
7. **Verify Automatic Control**
   - Heat the DHT11 slightly (e.g., by hand or warm air) to simulate high temperature → fan should turn ON.
   - Let soil dry or remove sensor → pump should turn ON when above threshold.
   - NeoPixel light control is manual (use Blynk V12), unless you re-add LDR-based automation later.
8. **Test Manual Override**
   - In Blynk, set manual control widget (V10, V11, V12) to:
     - `1` → device should force ON regardless of conditions.
     - `2` → device should force OFF regardless of conditions.
     - `0` → revert to automatic mode.

---

### 9. Suggested FYP Report Sections (Using This Project)

- **Introduction**
  - Motivation for smart agriculture, water saving, and automation.
- **Literature Review**
  - Smart greenhouse systems, IoT in agriculture, ESP32 + Blynk applications.
- **System Design**
  - Block diagram of sensors, ROBO ESP32, actuators, cloud, and user.
  - Explanation of each component (referencing Robo ESP32 features such as built-in motor driver, Grove ports, etc. from \[[Robo ESP32 product page](https://my.cytron.io/p-robo-esp32?r=1)\]).
- **Hardware Implementation**
  - Detailed wiring, pin assignment tables, greenhouse structure.
- **Software Implementation**
  - Flowchart of control logic.
  - Explanation of Blynk integration and main functions in `smart_greenhouse.ino`.
- **Results and Discussion**
  - Screenshots of Blynk app, sensor graphs, and responses to environmental changes.
- **Conclusion and Future Work**
  - Summary and ideas such as using more sensors (CO₂, pH), cloud database, data logging, AI-based prediction.

---

### 10. Next Steps / Extensions

- Add **data logging** (e.g., Blynk datastream history or external database).
- Use **more advanced sensors** (DHT22, capacitive soil moisture, BH1750 light sensor).
- Implement **scheduling** for lights or irrigation.
- Integrate with **Node-RED** or other platforms (see related ESP32 & Node-RED tutorials linked on the Robo ESP32 page \[[Robo ESP32 product page](https://my.cytron.io/p-robo-esp32?r=1)\]).

