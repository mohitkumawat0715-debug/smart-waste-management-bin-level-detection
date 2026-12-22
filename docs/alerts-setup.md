# Automation & Alerts Setup Guide (Email, IFTTT Webhook & SMS)

This guide explains how to connect the Smart Waste Management System to **Node-RED Email**, **IFTTT Webhooks**, and **SMS** notifications while preventing alert fatigue using **Hysteresis** and **Cooldown** logic.

---

## 1. Anti-Spam Alert Controls (Built into Firmware)

To prevent flooding sanitation staff with repeat messages every 5 seconds:

- **Hysteresis (80% ON / 70% OFF):** The Full alert latches **ON** when `level > 80%` and only turns **OFF** once the bin is emptied below **`70%`**. This prevents rapid ON/OFF flickering if waste settles between 79% and 80%.
- **30-Minute Cooldown (`ALERT_COOLDOWN_MS`):** Once `"Bin Full!"` is published to `smartbin/node1/alert`, the ESP32 mutes repeat MQTT alerts for **30 minutes** (or until the bin drops below 70%).

---

## 2. Node-RED Email Alert Configuration

The flow in [docs/nodered-flow.json](nodered-flow.json) includes:

1. **Function Node (`Email Alert Rule (level > 80%)`):**
   ```javascript
   if (msg.payload.level > 80)
     return {
       topic: "Smart Waste Alert: Bin 1 Full",
       payload: "⚠️ Bin 1 is almost full! Please schedule pickup."
     };
   else
     return null;
   ```
2. **Rate Limit Node (`delay_cooldown`):** Limits outbound emails to **1 message per 30 minutes** (dropping intermediate repeats).
3. **Email Node (`node-red-node-email`):**
   - Install `node-red-node-email` via **Menu → Manage Palette → Install**.
   - Double-click **Send Email to Sanitation Staff** and configure:
     - **To:** `staff-alerts@your-municipality.org`
     - **Server:** `smtp.gmail.com`
     - **Port:** `465` (Use Secure Connection / TLS checked)
     - **Userid:** Your Gmail address
     - **Password:** Your 16-character **Google App Password** (not your main account password).

---

## 3. IFTTT Webhook Setup (Email, SMS, or Mobile Push)

IFTTT Webhooks let you trigger **Email**, **SMS**, **Telegram**, or **Mobile Push** notifications from either **ESP32** (`HTTPClient`) or **Node-RED** (`http request` node) with zero backend server setup:

### Step A — Create the IFTTT Applet
1. Go to [https://ifttt.com/create](https://ifttt.com/create).
2. Click **If This** → search **Webhooks** → select **Receive a web request**.
3. Set **Event Name** to `bin_full`.
4. Click **Then That** → choose **Email**, **SMS**, or **Notifications (IFTTT App)**.
5. Set the message template:
   ```text
   ⚠️ Smart Waste Alert: {{Value1}} is at {{Value2}}% capacity! {{Value3}}
   ```
6. Save the applet, then visit **Webhooks → Documentation** to copy your **Webhook Key**.

### Step B — Test Your Webhook via `curl`
```bash
curl -X POST https://maker.ifttt.com/trigger/bin_full/with/key/YOUR_IFTTT_KEY \
  -H "Content-Type: application/json" \
  -d '{"value1":"Bin 1 (Main Plaza)","value2":"88.0","value3":"Please schedule pickup."}'
```

### Step C — Optional ESP32 / Node-RED Trigger
- **In Node-RED:** Add an `http request` node (`POST`) pointing to `https://maker.ifttt.com/trigger/bin_full/with/key/YOUR_IFTTT_KEY` and wire it after the **Rate Limit (30 min)** node.
- **In ESP32 (`firmware/main.ino`):** Call `HTTPClient::POST()` inside the cooldown block of `evaluateAlertRules()` when `level > 80%`.

---

## 4. SMS Alert Example (Twilio Webhook)

For production municipal SMS dispatch, connect Node-RED (`node-red-node-twilio` or `http request` POST) to **Twilio Programmable Messaging**:

```bash
curl -X POST "https://api.twilio.com/2010-04-01/Accounts/YOUR_ACCOUNT_SID/Messages.json" \
  --data-urlencode "From=+15551234567" \
  --data-urlencode "To=+15559876543" \
  --data-urlencode "Body=⚠️ Bin 1 is almost full (88%)! Please schedule pickup." \
  -u YOUR_ACCOUNT_SID:YOUR_AUTH_TOKEN
```
