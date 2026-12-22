# ThingSpeak Setup Guide — Smart Waste Management System

ThingSpeak provides cloud time-series storage, built-in charting, and MATLAB Analytics for historical fill-rate trends and pickup route optimization.

---

## 1. Create a ThingSpeak Account & Channel

1. Go to [https://thingspeak.com](https://thingspeak.com) and sign in with your MathWorks account (or create a free account).
2. Navigate to **Channels → My Channels → New Channel**.
3. Fill in the Channel details:
   - **Name:** `Smart Waste Bin — Node 1`
   - **Description:** `ESP32 + HC-SR04 + DHT11 + MQ-135 Bin Fill-Level & Environmental Telemetry`
4. Enable and label the 4 Channel Fields exactly as follows:

| Field | Label | Unit | Source Sensor |
| :---: | :--- | :---: | :--- |
| **Field 1** | `Fill Level` | `%` | HC-SR04 Ultrasonic (`0–100%`) |
| **Field 2** | `Temperature` | `°C` | DHT11 |
| **Field 3** | `Humidity` | `%` | DHT11 |
| **Field 4** | `Gas / Odor` | `ADC (0–4095)` | MQ-135 |
| *(Optional)* **Field 5** | `Est. Time to Full` | `Hours` | MATLAB Analysis Script |

5. Click **Save Channel** at the bottom of the page.

---

## 2. Retrieve Your Channel ID & Write API Key

1. Open your newly created channel and note the **Channel ID** (displayed at the top of the channel page, e.g., `2541890`).
2. Click the **API Keys** tab.
3. Copy your **Write API Key** (e.g., `ABCD1234EFGH5678`).
   - Also keep your **Read API Key** handy if your channel is set to Private and you want to run MATLAB Analysis scripts.

---

## 3. Configure `firmware/main.ino`

Open [firmware/main.ino](../firmware/main.ino) and update the ThingSpeak credentials:

```cpp
#define ENABLE_THINGSPEAK  true   // Toggle ThingSpeak HTTP POST ON/OFF

const char* thingspeak_url     = "http://api.thingspeak.com/update";
const char* thingspeak_api_key = "YOUR_API_KEY"; // Paste your Write API Key here
```

The ESP32 posts data using the standard ThingSpeak endpoint:

```text
POST http://api.thingspeak.com/update
Body: api_key=YOUR_API_KEY&field1=level&field2=temp&field3=hum&field4=gas
```

> [!NOTE]
> **Rate Limit Tip:** The ESP32 publishes to HiveMQ MQTT every **5 seconds** for real-time dashboard updates and also calls `sendToThingSpeak()`. On the **ThingSpeak Free Tier**, updates faster than once every **15 seconds** return entry ID `0` (ignored by ThingSpeak) until the 15-second window elapses—this is normal and harmless, or you can throttle ThingSpeak posts to 15 seconds while keeping MQTT at 5 seconds.

---

## 4. Verify Data Ingestion

1. Flash `firmware/main.ino` to your ESP32 and open the Serial Monitor (`115200` baud).
2. Look for:
   ```text
   [ThingSpeak] HTTP 200 | Entry ID: 1 | api_key=...&field1=42.5&field2=28.6&field3=61.0&field4=1180
   ```
3. Open your ThingSpeak channel's **Private View** tab to confirm live graphs are plotting for **Field 1–4**.
