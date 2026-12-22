# Smart Waste Management & Bin Level Detection System

> **Project Status:** **All 10 Steps Complete ✅** — End-to-end IoT Smart Waste Monitoring, Dual Cloud Telemetry (HiveMQ MQTT + ThingSpeak), Predictive Time-to-Full Analytics, City Map & Route Export, IP65 Solar Enclosure, and Full Validation.

An end-to-end IoT pipeline designed to monitor waste bin fill levels and environmental conditions remotely, optimize collection schedules, reduce fuel and labor costs, and improve urban hygiene.

---

## Objective

Traditional municipal waste collection relies on fixed schedules, resulting in unnecessary truck dispatches to half-empty bins and overflow in high-traffic areas. This system addresses those inefficiencies by:

- **Remote Fill-Level Monitoring:** Continuously measuring bin capacity in real time using ultrasonic distance sensing.
- **Cost & Fuel Reduction:** Enabling demand-based waste collection so sanitation crews only service bins approaching full capacity.
- **Improved Urban Hygiene:** Preventing bin overflows and optionally tracking toxic gases, odor, temperature, and humidity to detect rapid waste decomposition before it becomes a public health hazard.

---

## System Architecture

![Smart Waste Management & Bin Level Detection System Architecture](images/architecture.png)

### End-to-End IoT Pipeline Flow

```text
Bin → Ultrasonic → ESP32 → MQTT → Dashboard → Alert → Staff Mobile App
```

### Pipeline Stages

1. **Sensing Layer:**
   - The **HC-SR04 Ultrasonic Sensor** mounted under the bin lid measures the distance to the waste surface to calculate the fill percentage.
   - Optional sensors (**MQ-135** for gas/odor and **DHT11/DHT22** for temperature and humidity) monitor air quality and organic decomposition inside the bin.
2. **Edge Processing & Power Layer:**
   - The **ESP32** microcontroller reads sensor data, computes the fill percentage, and handles local filtering and deep-sleep power management.
   - Powered by either a **5V DC supply** (indoor/grid-adjacent bins) or a **Li-ion battery + Solar Panel** setup (outdoor/off-grid municipal bins).
3. **Connectivity Layer:**
   - The ESP32 connects over **Wi-Fi** and publishes telemetry payloads to an **MQTT Broker (Mosquitto)** for low-overhead, real-time messaging, or sends data via **HTTP** to cloud IoT platforms (**ThingSpeak / Blynk**).
4. **Cloud UI & Analytics Layer:**
   - **Node-RED Dashboard**, **Blynk**, or **ThingSpeak** visualizes real-time fill levels, historical fill trends, gas/odor readings, and bin status indicators.
5. **Notification Layer:**
   - Automated threshold rules (e.g., fill level ≥ 80% or high gas/odor detection) trigger alerts dispatched directly to the **Staff Mobile App** for timely waste collection.

---

## Core Components

| Category | Component | Role / Function | Status |
| :--- | :--- | :--- | :--- |
| **Microcontroller** | **ESP32** (Wi-Fi enabled) | Reads sensors, calculates fill level, manages power, and transmits telemetry via Wi-Fi | Core |
| **Main Sensor** | **HC-SR04 Ultrasonic Sensor** | Measures distance from bin lid to waste surface to determine fill percentage | Core |
| **Optional Sensor** | **MQ-135 Gas Sensor** | Detects hazardous gases and foul odors (ammonia, methane, sulfides, smoke) | Optional |
| **Optional Sensor** | **DHT11 / DHT22** | Monitors internal bin temperature and humidity to track waste decomposition | Optional |
| **Connectivity** | **Wi-Fi → MQTT (Mosquitto)** or **HTTP** | Lightweight pub/sub messaging via MQTT or REST/HTTP telemetry to ThingSpeak / Blynk | Core |
| **Power Supply** | **5V Supply** or **Li-ion Battery + Solar Panel** | Powers the ESP32 and sensors; solar + Li-ion enables autonomous outdoor deployment | Core |
| **Cloud UI** | **Node-RED Dashboard / Blynk / ThingSpeak** | Real-time visualization of bin fill levels, environmental metrics, and status logs | Core |
| **Notifications** | **Alert Engine → Staff Mobile App** | Sends real-time threshold alerts (push/SMS/app notification) to sanitation staff | Core |

---

## Working Principle & Sensor Placement

![HC-SR04 Sensor Placement and Working Principle](images/sensor-placement.png)

### How Ultrasonic Fill-Level Sensing Works

1. **Downward Lid Mounting:** The **HC-SR04 Ultrasonic Sensor** is mounted inside the bin's lid facing directly downward toward the waste surface.
2. **Time-of-Flight Measurement:** The ESP32 sends a 10 µs trigger pulse to the HC-SR04, which emits a 40 kHz ultrasonic burst. The wave reflects off the waste surface back to the sensor's receiver, and the ESP32 measures the round-trip echo duration ($t$):
   $$\text{Distance (cm)} = \frac{t \times 0.0343}{2}$$
3. **Inverse Fill Relationship:** As waste accumulates inside the bin, the measured distance from the lid to the waste surface **decreases**.
4. **Fill Percentage Formula:**
   $$\text{Fill \%} = \frac{\text{Bin Depth} - \text{Distance}}{\text{Bin Depth}} \times 100$$

### Distance vs. Fill-Level Table (Example: 30 cm Bin Depth)

| Measured Distance (cm) | Calculated Fill % | Bin Status | Recommended Action |
| :---: | :---: | :---: | :--- |
| **≈ 30 cm** (26–30 cm) | **0% – 13%** | **Empty** | Normal monitoring; no dispatch needed |
| **≈ 15 cm** (6–15 cm) | **50% – 80%** | **Half-Full** | Continue monitoring; log fill trend |
| **≤ 5 cm** (2–5 cm) | **≥ 83% – 100%** | **Full** | Trigger alert to sanitation staff before overflow |

### Calibration Thresholds

The ESP32 firmware ([firmware/main.ino](firmware/main.ino)) uses configurable constants so the system can be calibrated to any physical bin size:

- **`BIN_DEPTH_CM = 30.0`** — Full internal depth measured from the HC-SR04 transducer face to the empty bin floor (`Distance ≈ 30 cm` → **Empty**).
- **`THRESHOLD_HALF_CM = 15.0`** — Mid-point threshold (`Distance ≤ 15 cm` → **Half-Full**).
- **`THRESHOLD_FULL_CM = 5.0`** — Pre-overflow alert threshold (`Distance ≤ 5 cm` → **Full**). Leaving a 5 cm safety margin respects the HC-SR04's ~2 cm minimum blind zone and ensures alerts fire *before* waste touches the sensor or overflows.
- **Noise Filtering:** Multiple consecutive samples are averaged with a 60 ms delay between bursts to eliminate echo jitter from irregular waste surfaces.

### Foam / Acoustic Shield Protection Note

> [!IMPORTANT]
> **Preventing False Echoes from Bin Walls:** The HC-SR04 has an effective measuring cone of ~15°. In narrow or rigid plastic/metal bins, side-lobe acoustic reflections off the inner bin walls can cause premature false readings.
>
> **Mitigation:** Mount a **soft acoustic foam collar or narrow cylindrical shield** around the HC-SR04 transducers (flush with or slightly extending past the transducer rims without obstructing the direct downward path). This dampens stray lateral waves, focuses the beam downward onto the waste surface, and also helps shield the PCB from condensation and dust inside the bin.

---

## Wiring & Circuit Connections

![ESP32 Smart Waste Management Circuit Diagram](images/circuit-diagram.png)

### Wiring Table

| Sensor / Module | Pin | ESP32 GPIO | Note |
| :--- | :---: | :---: | :--- |
| **HC-SR04** *(Main)* | `VCC` | `5V (VIN)` | Requires 5V power for accurate ultrasonic burst |
| **HC-SR04** *(Main)* | `GND` | `GND` | Common ground |
| **HC-SR04** *(Main)* | `TRIG` | `GPIO 5` | 10 µs trigger output from ESP32 |
| **HC-SR04** *(Main)* | `ECHO` | `GPIO 18` | **Use 1 kΩ + 2 kΩ voltage divider (5V → 3.3V)** |
| **MQ-135** *(Optional)* | `VCC` | `5V (VIN)` | Heater coil requires regulated 5V supply |
| **MQ-135** *(Optional)* | `GND` | `GND` | Common ground |
| **MQ-135** *(Optional)* | `AO` | `GPIO 34` | Analog output (ADC1 channel; works safely alongside Wi-Fi) |
| **DHT11** *(Optional)* | `VCC` | `3.3V` | Compatible with 3.3V supply |
| **DHT11** *(Optional)* | `GND` | `GND` | Common ground |
| **DHT11** *(Optional)* | `DATA` | `GPIO 4` | Digital 1-wire data (add 10 kΩ pull-up if using bare sensor) |
| **Green LED** *(Status)* | `Anode (+)` | `GPIO 25` | ON when bin is **EMPTY** (`< 50%`) via 220 Ω resistor |
| **Relay / Buzzer / Red LED** | `IN / (+)` | `GPIO 26` | Blinks & activates local **"Bin Full"** alert when `> 80%` (resets `< 70%`) |
| **Yellow LED** *(Status)* | `Anode (+)` | `GPIO 27` | ON when bin is **HALF-FULL** (`50% – 80%`) via 220 Ω resistor |
| **18650 Battery Monitor** | `B+ (Divider)` | `GPIO 35` | Analog ADC1 via `100 kΩ / 100 kΩ` voltage divider for live Battery % |
| **Power Supply** | `5V / GND` | `USB` or `VIN / GND` | USB 5V (Demo) or 5V Solar + TP4056 + 18650 Battery (Deployment) |

### Electrical Safety Note

> [!CAUTION]
> **Never connect HC-SR04 ECHO directly to ESP32 without a voltage divider.**
>
> The HC-SR04 operates at **5V** and outputs a **5V** signal on its `ECHO` pin, whereas ESP32 GPIO pins are **3.3V logic only**. Connecting `ECHO` directly can permanently damage `GPIO 18` or the ESP32 chip. Always step down the `ECHO` signal using a **1 kΩ (R1)** and **2 kΩ (R2)** resistor divider:
>
> ```text
> HC-SR04 ECHO (5V) ──[ 1 kΩ ]──┬──▶ ESP32 GPIO 18 (≈ 3.33V)
>                               │
>                            [ 2 kΩ ]
>                               │
>                              GND
> ```

---

## Firmware & MQTT Publishing

The ESP32 firmware ([firmware/main.ino](firmware/main.ino)) acquires sensor readings every **5 seconds** (using 5-sample ultrasonic averaging), computes the fill percentage (`level = 100 - (distance / 30.0 * 100.0)`, clamped `0–100%`), and publishes JSON telemetry over Wi-Fi to the public **HiveMQ MQTT Broker** (`broker.hivemq.com`, port `1883`, client ID `BinNode1`).

### Required Arduino Libraries

Install these libraries via **Arduino IDE → Library Manager** before uploading:
- `WiFi.h` *(included with the ESP32 Board Package)*
- `PubSubClient` *(by Nick O'Leary)*
- `DHT sensor library` *(by Adafruit, plus `Adafruit Unified Sensor`)*

### MQTT Topics Table

| Topic Type | MQTT Topic | Broker & Port | Trigger / Frequency | Payload Format |
| :--- | :--- | :--- | :--- | :--- |
| **Data Topic** | `smartbin/node1/data` | `broker.hivemq.com:1883` | Every **5 seconds** | JSON object with fill level, temp, humidity, gas & distance |
| **Alert Topic** | `smartbin/node1/alert` | `broker.hivemq.com:1883` | When **`level > 80%`** | Plain text `"Bin Full!"` *(also activates local Relay/Buzzer on GPIO 26)* |

### JSON Payload Example

Published to `smartbin/node1/data`:

```json
{
  "level": 83.3,
  "temp": 29.4,
  "hum": 64.0,
  "gas": 1420,
  "distance": 5.0
}
```

When `level > 80.0`, the ESP32 immediately publishes `"Bin Full!"` to `smartbin/node1/alert` and sets `GPIO 26` **HIGH** to trigger the local buzzer/LED.

### How to Test with HiveMQ

1. Open [firmware/main.ino](firmware/main.ino) in Arduino IDE and replace `"Your_SSID"` and `"Your_Password"` with your Wi-Fi credentials.
2. Flash the sketch to your ESP32 and open the **Serial Monitor** at `115200` baud to confirm Wi-Fi and MQTT (`BinNode1`) connections.
3. Open the **HiveMQ WebSocket Client** (https://www.hivemq.com/demos/websocket-client/) or **MQTT Explorer**:
   - **Host:** `broker.hivemq.com`
   - **Port:** `8884` (WebSocket TLS in browser) or `1883` (TCP in MQTT Explorer)
   - Click **Connect**.
4. Under **Subscriptions**, subscribe to:
   - `smartbin/node1/data` *(to watch live JSON packets arrive every 5 seconds)*
   - `smartbin/node1/alert` *(to watch `"Bin Full!"` alerts trigger)*
5. Place a hand or flat cardboard surface within **5 cm** of the HC-SR04 sensor to simulate a full bin (`level > 80%`) and verify that `"Bin Full!"` appears on `smartbin/node1/alert` while the local buzzer/LED on `GPIO 26` turns **ON**.

---

## Dashboard & Cloud Visualization

Two cloud visualization options are provided so municipal or maintenance staff can monitor multiple bins in real time and respond to overflow alerts:

![Smart Waste Management Live Web Dashboard Preview](images/dashboard-preview.png)

### Option B — Live Web Dashboard (Main Deliverable, Zero Install)

The standalone web dashboard ([dashboard/index.html](dashboard/index.html)) runs directly in any modern browser with no server or Node-RED installation required:

- **Live MQTT Connection:** Connects to `broker.hivemq.com` over WebSocket (`ws://broker.hivemq.com:8000/mqtt` or `wss://...:8884/mqtt`) via **MQTT.js**, subscribing to `smartbin/node1/data` and `smartbin/node1/alert`.
- **Multi-Bin Monitoring (3 Bin Cards):**
  - **Bin 1 (Main Plaza):** Live telemetry from the ESP32 (`BinNode1`).
  - **Bin 2 (Metro Gate) & Bin 3 (Central Park):** Simulated municipal fleet data for multi-bin demonstration.
- **Blynk-Style Widgets & Virtual Pins:**
  - **`V1` (Gauge + Progress Bar):** Bin Fill % with color-coded status badges (**GREEN** Empty / **YELLOW** Half-Full / **RED** Full).
  - **`V2` (Metric Tile):** Temperature (°C) from DHT11.
  - **`V3` (Metric Tile):** Humidity (%) from DHT11.
  - **LED Alert & Live Graph:** Pulsing red LED alert indicator + **Chart.js** live trend graph with an 80% threshold line.
- **Interactive Alert Panel:** When `level > 80%` (or `"Bin Full!"` arrives on `smartbin/node1/alert`), a red **"Bin Full! - Staff Notified"** banner appears with a one-click **Acknowledge Alert** button and timestamped event log.

#### How to Run the Live Web Dashboard

1. Open [dashboard/index.html](dashboard/index.html) directly by double-clicking it (or serve locally with `python -m http.server 8080` and visit `http://localhost:8080/dashboard/`).
2. Confirm the top-right badge shows **Connected: broker.hivemq.com**.
3. Power on your ESP32 running [firmware/main.ino](firmware/main.ino) — **Bin 1** and the live chart will update automatically every 5 seconds.
4. *(Optional Demo Mode)* Use the **Test Empty**, **Test Half**, and **Test Full (>80%)** buttons in the top bar to preview alerts and acknowledgments even without hardware connected.

### Option A — Node-RED Dashboard (Flow File & Setup)

An importable Node-RED flow is provided in [docs/nodered-flow.json](docs/nodered-flow.json):

- **Flow Pipeline:** `MQTT In (smartbin/node1/data)` → `JSON Parser` → `ui_gauge` (fill level, red > 80%), `ui_chart` (trend over time), `ui_switch` (manual alert acknowledgment), and a threshold function node (`level > 80%` → red alert banner + email/SMS notification hook).
- **How to Import & Capture Screenshots in Node-RED:**
  1. Install Node-RED and `node-red-dashboard` (`npm install -g node-red` and install `node-red-dashboard` via Palette Manager).
  2. Open Node-RED (`http://localhost:1880`), press **Ctrl+I** (**Import**), and select [docs/nodered-flow.json](docs/nodered-flow.json).
  3. Click **Deploy**, then open the dashboard UI at `http://localhost:1880/ui` to view the live gauge, trend chart, and acknowledgment switch (and take a screenshot if documenting a local Node-RED instance).

### Node-RED vs. Live Web Dashboard Comparison

| Feature | Node-RED Dashboard (Option A) | Live Web Dashboard (Option B) |
| :--- | :--- | :--- |
| **Setup Requirement** | Requires Node.js, Node-RED & `node-red-dashboard` | Zero install — open `dashboard/index.html` in any browser |
| **MQTT Connectivity** | Native TCP MQTT (`broker.hivemq.com:1883`) | MQTT.js over WebSocket (`broker.hivemq.com:8000` / `8884`) |
| **Visual Customization** | Standard Material widgets (`ui_gauge`, `ui_chart`, `ui_switch`) | Full custom UI (SVG gauges, Chart.js, Blynk V1–V3 tiles, red alert banner) |
| **Backend Automations** | Built-in server-side Email / SMS / DB / Webhook nodes | Client-side alerts & logs (best paired with cloud webhook/backend) |
| **Best Use Case** | Municipal server / Raspberry Pi gateway with automated Email/SMS | Instant demos, mobile/desktop viewing & lightweight GitHub Pages hosting |

---

## Cloud Analytics (ThingSpeak & AWS IoT)

To analyze historical fill-rate trends and optimize municipal pickup routes, the ESP32 publishes simultaneously to **HiveMQ MQTT** *(real-time live updates)* and **ThingSpeak** *(historical cloud storage & analytics)* via HTTP POST (controlled by `#define ENABLE_THINGSPEAK true` in [firmware/main.ino](firmware/main.ino)).

### 1. ThingSpeak Cloud Storage (Main)

Data is sent to `api.thingspeak.com/update` with the following channel field mapping:

| ThingSpeak Field | Metric | Unit | Purpose |
| :---: | :--- | :---: | :--- |
| **Field 1** | Fill Level | `%` | Primary capacity metric for trend & time-to-full analytics |
| **Field 2** | Temperature | `°C` | Tracks ambient / internal decomposition temperature |
| **Field 3** | Humidity | `%` | Monitors moisture buildup inside the waste bin |
| **Field 4** | Gas / Odor | `ADC (0–4095)` | Logs MQ-135 gas spikes for urban hygiene tracking |

👉 Full setup instructions (Channel creation, Channel ID & Write API Key): [docs/thingspeak-setup.md](docs/thingspeak-setup.md)

### 2. Predictive Analytics — Time-to-Full Estimation

Both the **Live Web Dashboard** ([dashboard/index.html](dashboard/index.html)) and **ThingSpeak MATLAB Analysis** compute how soon a bin will reach 100% capacity:

$$\text{Fill Rate (\%/hr)} = \frac{\text{Current Level} - \text{Previous Level}}{\Delta t_{\text{hours}}}$$

$$\text{Estimated Time to Full (hrs)} = \frac{100 - \text{Current Level}}{\text{Fill Rate}}$$

- The dashboard displays **"Estimated Time to Full: ~ X.X hours"**, **Fill Rate per Hour**, **Remaining Capacity**, and a **Pickup Recommendation** (*Routine* / *Plan Next Shift* / *Priority Pickup*).
- 👉 Complete formula & ready-to-use **ThingSpeak MATLAB Analysis** script: [docs/time-to-full-formula.md](docs/time-to-full-formula.md)

### 3. AWS IoT Core Enterprise Architecture (Advanced Version)

For city-wide deployments scaling to thousands of smart bins, the pipeline upgrades to a serverless **AWS IoT Core** architecture:

```mermaid
flowchart LR
    ESP["ESP32 Smart Bin<br/>(X.509 mTLS MQTT)"] --> IOT["AWS IoT Core<br/>(MQTT Broker & Rules)"]
    IOT --> LMB["AWS Lambda<br/>(Fill-Rate & Time-to-Full)"]
    LMB --> DDB["Amazon DynamoDB<br/>(State & History)"]
    LMB --> SNS["Route Alerts<br/>(Amazon SNS / Staff App)"]
```

- **ESP32 → AWS IoT Core:** Encrypted MQTT over TLS (port 8883) with per-device X.509 certificates.
- **AWS Lambda & DynamoDB:** Serverless fill-rate computation and NoSQL time-series storage.
- **Route Alerts:** Triggers SMS/Push dispatch alerts and feeds full-bin locations into dynamic collection route planning.
- 👉 Detailed enterprise architecture breakdown: [docs/aws-architecture.md](docs/aws-architecture.md)

---

## Automation & Alerts

Automated local and remote alert rules ensure municipal staff are notified **before** a bin overflows—without alert spam or flickering indicators.

### Automation & Alerts Rules Table

| Fill Level | Bin Status | Local Indicator & Action | Remote Notification |
| :---: | :---: | :--- | :--- |
| **`< 50%`** | **EMPTY** | **Green LED (`GPIO 25`) ON** • Yellow LED OFF • Buzzer OFF | None (normal telemetry every 5s) |
| **`50% – 80%`** | **HALF** | **Yellow LED (`GPIO 27`) ON** • Green LED OFF • Buzzer OFF | None (logged to dashboard & ThingSpeak) |
| **`> 80%`** | **FULL** | **Red LED / Buzzer (`GPIO 26`) ON + Blinking** • Green/Yellow OFF | Publishes `"Bin Full!"` to `smartbin/node1/alert` + **Email / IFTTT Webhook / SMS** |

### Anti-Spam Reliability Controls

- **Hysteresis (`> 80%` ON / `< 70%` OFF):** Once triggered above `80%`, the Full alert stays latched until the bin is emptied below **`70%`**, preventing rapid ON/OFF flickering if readings fluctuate around `79–80%`.
- **30-Minute Alert Cooldown (`ALERT_COOLDOWN_MS`):** Instead of repeating alerts every 5 seconds, the ESP32 publishes `"Bin Full!"` **once per Full event** (and at most once every **30 minutes** until the bin drops below `70%`).
- **Node-RED Email & IFTTT/SMS Webhooks:** [docs/nodered-flow.json](docs/nodered-flow.json) includes a `level > 80%` Email Alert function node (`⚠️ Bin 1 is almost full! Please schedule pickup.`) paired with a 30-minute rate limiter and `e-mail` node.
- **Dashboard Test & History:** [dashboard/index.html](dashboard/index.html) includes an **Alert Settings & History Log** panel with a **🔔 Test Alert** button to test the buzzer tone, red alert banner, and notification log on demand.
- 👉 Full Email, IFTTT Webhook & Twilio SMS setup guide: [docs/alerts-setup.md](docs/alerts-setup.md)

---

## Enclosure & Power Management

To guarantee reliable outdoor performance with minimal maintenance, the node uses a weatherproof **IP65 lid-mounted enclosure** powered by a **5V Solar Panel + 18650 Li-ion battery** and **ESP32 Deep Sleep**.

![Weatherproof IP65 Enclosure & Solar Power Management](images/enclosure-diagram.png)

### 1. Weatherproof IP65 Enclosure Design
- **IP65 Plastic Junction Box:** Mounted underneath the bin lid to shield the ESP32, TP4056 charger, and 18650 battery from rain, dust, and internal liquids.
- **Acrylic Shield + Foam Collar:** Protects the downward-facing **HC-SR04** ultrasonic module from dust/moisture while preventing side-wall echoes.
- **Insect-Mesh Vent Holes:** Allow accurate air/gas/humidity sampling for **DHT11** & **MQ-135** while blocking insects and debris.
- **PG7 Waterproof Cable Glands:** Seal the external **5V 1W Solar Panel** wire passing through the top of the bin lid.
- 👉 Full mechanical details: [docs/enclosure-design.md](docs/enclosure-design.md)

### 2. Solar + Battery Power Chain & Deep Sleep
- **Power Path:** `5V 1W Solar Panel → TP4056 Charger → 18650 Li-ion (3.7V 2600mAh) → Boost 5V / LDO 3.3V → ESP32`
- **Battery % Monitoring:** Measured via **ESP32 `GPIO 35`** through a `100 kΩ / 100 kΩ` voltage divider and displayed on the live dashboard alongside the **Solar Charging** indicator.
- **Deep Sleep Toggle (`firmware/main.ino`):** `#define ENABLE_DEEP_SLEEP false` by default so live 5-second dashboard demos work uninterrupted. Setting it to `true` wakes the ESP32 every **15 minutes** (`esp_sleep_enable_timer_wakeup(15 * 60 * 1000000)`), publishes to MQTT + ThingSpeak, and returns to deep sleep.
- 👉 Full circuit & battery calculations: [docs/power-management.md](docs/power-management.md)

### Power Budget Table (`3.7V 2600 mAh` 18650 Cell)

| Operating Mode | Typical Current | Average Current | Est. Battery Life (No Solar) | With 5V 1W Solar Panel |
| :--- | :---: | :---: | :---: | :---: |
| **Demo Mode (Always Active Wi-Fi, 5s loop)** | `~180 mA` | `180 mA` | `~11.5 hours` | Use USB 5V for live demo |
| **Deployment: ESP32 Active Burst (5s / 15m)** | `~180 mA` | `1.00 mA` | — | — |
| **Deployment: ESP32 Deep Sleep (895s / 15m)** | `~20 µA` | `0.02 mA` | — | — |
| **Deployment Total (incl. Regulator Quiescent)** | — | **`~1.17 mA`** | **`~74 days`** | **24×7 Autonomous** |

---

## City-Level & Campus Integration

To scale from a single bin prototype to a city-wide or campus-wide smart waste network:

- **Unique Per-Bin MQTT Topics:** Each ESP32 node configures `#define BIN_ID "node1"` (`node2`, `node3`, …) and GPS coordinates (`BIN_LAT`, `BIN_LON`) in [firmware/main.ino](firmware/main.ino), publishing to `smartbin/{id}/data` and `smartbin/{id}/alert`.
- **Wildcard Cloud Ingestion:** Both [dashboard/index.html](dashboard/index.html) and [docs/nodered-flow.json](docs/nodered-flow.json) subscribe to `smartbin/+/data` so newly deployed bins automatically appear on the map.
- **Geolocation Map Markers (Leaflet + Node-RED `worldmap`):**
  - 🟢 **Green (`< 50%`):** Empty — skip on current pickup route.
  - 🟡 **Yellow (`50% – 80%`):** Half-Full — monitor or bundle if en route.
  - 🔴 **Red (`> 80%`):** Full — mandatory priority collection stop.
- **GIS & Google Maps Route Export:** The live dashboard includes one-click **🗺️ Open Optimized Route (Google Maps)** (multi-stop turn-by-turn directions prioritizing full bins) and **📥 Export GeoJSON (GIS)** (`smartbins-route.geojson` for QGIS / ArcGIS / Google Earth).
- 👉 Full multi-bin network & Node-RED `worldmap` guide: [docs/city-campus-integration.md](docs/city-campus-integration.md)

---

## Testing & Validation

Full test methodology, 5 cm–100 cm ultrasonic calibration logs, and integration verification are documented in [docs/testing-validation.md](docs/testing-validation.md).

### Testing Results Summary

| Test ID | Test Case | Target / Criteria | Result / Outcome | Status |
| :---: | :--- | :--- | :--- | :---: |
| **Test 1** | **Ultrasonic Accuracy** (5–100 cm) | Error `< ±2.0 cm` | Max error `±1.4 cm` (MAE `0.60 cm`) | **PASS ✅** |
| **Test 2** | **Fill Level % & Dashboard Gauge** | Empty `0%`, Half `50%`, Full `90%` | Exact match on SVG gauge, bar & LEDs | **PASS ✅** |
| **Test 3** | **Alert Hysteresis & Cooldown** | ON `> 80%`, OFF `< 70%`, 30m cooldown | Zero flickering; no 5s alert spam | **PASS ✅** |
| **Test 4** | **False Trigger Immunity** | Reject reflection / moisture spikes | 5-sample **Median Filter** (`ULTRASONIC_SAMPLES 5`) + foam shield → 0 false triggers | **PASS ✅** |
| **Test 5** | **Battery Endurance** (`2600 mAh`) | Deep Sleep `> 7 Days` | Demo `~11.5 hrs` • Deep Sleep `~74 days` (24×7 w/ Solar) | **PASS ✅** |
| **Test 6** | **MQTT + ThingSpeak + Dashboard** | All 3 active simultaneously | Live 5s MQTT + ThingSpeak Fields 1–4 + Map/Analytics | **PASS ✅** |

---

## Industry Relevance

Smart waste monitoring is a foundational pillar of modern **Smart Cities**, transforming municipal sanitation from reactive, static schedules into data-driven operations:

- **Smart Cities:** Cities worldwide deploy IoT-connected bins to cut collection fleet mileage by 20–40%, lower municipal carbon emissions, reduce street litter and overflow incidents, and improve sanitation SLA compliance.
- **Enevo:** Uses wireless ultrasonic fill-level sensors paired with cloud analytics and dynamic route optimization to forecast when containers will be full and schedule efficient pickups.
- **Bigbelly:** Deploys solar-powered smart waste and recycling stations equipped with fill-level sensors and cloud management software to maximize capacity and reduce collection frequency in high-density urban areas.
- **Ecube Labs:** Combines ultrasonic fill-level sensors (*CleanFLEX*) with a cloud platform (*CleanCityNetworks*) to provide real-time fill monitoring, overflow alerts, and predictive route planning for municipalities and waste haulers.

---

## Project Folder Structure

```text
5.Smart Waste Management & Bin Level Detection System/
├── images/                      # System architecture, sensor placement, circuit, dashboard & enclosure
│   ├── architecture.png
│   ├── sensor-placement.png
│   ├── circuit-diagram.png
│   ├── dashboard-preview.png
│   └── enclosure-diagram.png
├── dashboard/                   # Standalone live web dashboard (MQTT.js + Chart.js + Leaflet)
│   └── index.html               # 3 Bin Cards, Battery/Solar, Time-to-Full, City Map & Route Export
├── firmware/                    # ESP32 microcontroller source code
│   └── main.ino                 # Median Filter, MQTT, ThingSpeak, Hysteresis/Cooldown & Deep Sleep
├── docs/                        # Setup guides, analytics, alerts, hardware & validation docs
│   ├── nodered-flow.json        # Importable Node-RED flow (Gauge/Chart/Ack + Email + Worldmap)
│   ├── thingspeak-setup.md      # ThingSpeak Channel, Field 1-4 & API Key setup guide
│   ├── time-to-full-formula.md  # Fill Rate / Time-to-Full math + ThingSpeak MATLAB script
│   ├── aws-architecture.md      # Enterprise AWS IoT Core -> Lambda -> DynamoDB -> Route Alerts
│   ├── alerts-setup.md          # Node-RED Email, IFTTT Webhook & Twilio SMS setup guide
│   ├── enclosure-design.md      # IP65 box, acrylic shield, mesh vents & PG7 cable glands
│   ├── power-management.md      # 5V Solar -> TP4056 -> 18650 -> Deep Sleep power budget
│   ├── city-campus-integration.md # Multi-bin MQTT, Node-RED Worldmap & GIS/Google Maps export
│   └── testing-validation.md    # Full Step 10 Testing & Validation Report (Tests 1–6)
├── .gitignore                   # Excludes node_modules, .env, API keys & credentials
└── README.md                    # Complete project guide (All 10 Steps Complete ✅)
```

---

## Final Project Status — All 10 Steps Complete ✅

- [x] **Step 1:** Architecture & Core Components (`images/architecture.png`, `README.md`)
- [x] **Step 2:** Working Principle & Sensor Placement (`images/sensor-placement.png`, `firmware/main.ino`)
- [x] **Step 3:** Wiring & Circuit Connections (`images/circuit-diagram.png`, 5V→3.3V ECHO voltage divider)
- [x] **Step 4:** Firmware — ESP32 Data Acquisition & HiveMQ MQTT Publishing
- [x] **Step 5:** Dashboard & Cloud Visualization (`dashboard/index.html`, `docs/nodered-flow.json`)
- [x] **Step 6:** Cloud Analytics — ThingSpeak HTTP POST, Time-to-Full Prediction & AWS IoT Architecture
- [x] **Step 7:** Automation & Alerts — Hysteresis (`>80%`/`<70%`), 30-Min Cooldown, Email & IFTTT/SMS
- [x] **Step 8:** Enclosure & Power Management — IP65 Box, 5V Solar + 18650 Battery & Deep Sleep
- [x] **Step 9:** City-Level / Campus Integration — Multi-Bin `smartbin/+/data`, Leaflet/Worldmap & Route Export
- [x] **Step 10:** Testing & Validation — 5-Sample Median Filter, Full Test Report & GitHub Release
