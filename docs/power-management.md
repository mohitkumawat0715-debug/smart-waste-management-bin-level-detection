# Power Management — Solar, 18650 Battery & ESP32 Deep Sleep

Outdoor municipal waste bins rarely have access to grid power. Combining a **5V 1W Solar Panel**, **TP4056 Li-ion charger**, **18650 battery**, and **ESP32 Deep Sleep** enables autonomous, maintenance-free operation for weeks without sunlight—and indefinitely with daily solar recharge.

---

## 1. Solar + Battery Power Architecture

```text
┌───────────────────┐     ┌───────────────────────┐     ┌────────────────────────┐     ┌──────────────────────────┐
│  5V 1W Solar      │────▶│  TP4056 Charger       │────▶│  18650 Li-ion Battery  │────▶│  MT3608 5V Boost (for    │
│  Panel (Top Lid)  │     │  (w/ DW01A Protection)│     │  3.7V  2600 mAh        │     │  HC-SR04/MQ-135/VIN) OR  │
└───────────────────┘     └───────────────────────┘     └───────────┬────────────┘     │  LDO 3.3V -> ESP32 3V3   │
                                                                    │                  └──────────────────────────┘
                                                                    ▼
                                                        [ 100 kΩ / 100 kΩ Divider ]
                                                                    │
                                                                    ▼
                                                        ESP32 GPIO 35 (Battery ADC)
```

### Component Roles
1. **5V 1W Solar Panel:** Mounted on top of the bin lid (~200 mA peak output in direct sunlight).
2. **TP4056 Charging Module (with Protection):** Safely regulates Li-ion charging (CC/CV to `4.2V`) and prevents over-charge, over-discharge (`< 2.5V`), and short circuits.
3. **18650 Li-ion Cell (`3.7V`, `2600 mAh`):** Stores ~`9.6 Wh` of energy for nighttime and multi-day cloudy operation.
4. **Voltage Regulation:**
   - **Option 1 (5V Sensors Included):** Use an **MT3608 5V Boost Converter** (or 5V power-bank module) to supply regulated `5V` to HC-SR04, MQ-135, and ESP32 `VIN`.
   - **Option 2 (Ultra-Low-Power 3.3V):** Use a low-quiescent-current 3.3V LDO (e.g., `HT7333` / `MCP1700`) directly to ESP32 `3V3` with a 3.3V-compatible ultrasonic sensor (e.g., `HC-SR04P` / `JSN-SR04T`).

---

## 2. Battery % Monitoring via ADC (`GPIO 35`)

To report live battery health on the dashboard:

- Connect the 18650 battery positive terminal (`B+`, `3.0V – 4.2V`) through a **`100 kΩ + 100 kΩ`** voltage divider to **ESP32 `GPIO 35`** (input-only ADC1 pin, safe with Wi-Fi).
- The divider halves the voltage (`4.2V → 2.1V`, well below ESP32's `3.3V` ADC limit) and draws negligible static current (`~21 µA`).
- Firmware calculation:
  $$V_{\text{bat}} = \frac{\text{ADC}}{4095} \times 3.3 \times 2.0$$
  $$\text{Battery \%} = \text{clamp}\left(\frac{V_{\text{bat}} - 3.0}{4.2 - 3.0} \times 100,\; 0,\; 100\right)$$

---

## 3. Power Budget Table & Battery Life Calculation

Assumes a standard **`3.7V 2600 mAh`** 18650 Li-ion battery (using `~80%` usable capacity = `2080 mAh` to preserve cell lifespan).

| Operating Mode | Typical Current Draw | Duty Cycle (15-Min Wake) | Average Current | Est. Runtime (No Solar) | With 5V 1W Solar Panel |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Demo Mode (Always Active Wi-Fi + Sensors)** | `~180 mA` | 100% Active | `180 mA` | **~11.5 hours** | Not recommended (USB/5V adapter) |
| **Deployment: ESP32 Active Burst** | `~180 mA` | 5 sec / 900 sec (`0.56%`) | `1.00 mA` | — | — |
| **Deployment: ESP32 Deep Sleep** | `~0.02 mA` (`20 µA`) | 895 sec / 900 sec (`99.44%`) | `0.02 mA` | — | — |
| **Regulator / Divider Quiescent** | `~0.15 mA` | 100% | `0.15 mA` | — | — |
| **Total Deployment Mode (Deep Sleep 15 min)** | — | **15-min interval** | **`~1.17 mA`** | **~74 days** *(2080 / 1.17 / 24)* | **Indefinite (24×7 Autonomous)** |

> [!NOTE]
> If the **MQ-135 gas heater** (~150 mA) is permanently powered, it dominates battery draw. For solar deployments, switch MQ-135 power through a **MOSFET controlled by an ESP32 GPIO** so the heater only powers on during wake cycles (or omit MQ-135 on off-grid nodes).

---

## 4. Deep Sleep Configuration in `firmware/main.ino`

In [firmware/main.ino](../firmware/main.ino):

```cpp
// Keep OFF (false) during live demo/testing — Deep Sleep pauses live 5s dashboard updates!
#define ENABLE_DEEP_SLEEP  false
const uint64_t DEEP_SLEEP_US = 15ULL * 60ULL * 1000000ULL; // 15 minutes
```

When `ENABLE_DEEP_SLEEP` is set to `true`:
1. ESP32 wakes up from timer interrupt.
2. Connects to Wi-Fi, reads HC-SR04 + DHT11 + MQ-135 + Battery ADC (`GPIO 35`).
3. Publishes telemetry to **HiveMQ MQTT** and **ThingSpeak**.
4. Calls `esp_sleep_enable_timer_wakeup(15ULL * 60ULL * 1000000ULL)` and `esp_deep_sleep_start()`.
