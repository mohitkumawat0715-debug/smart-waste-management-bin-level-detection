# City-Level & Campus Integration — Multi-Bin Network & Map Visualization

Scaling a single smart bin prototype into a **campus-wide or municipal smart-city network** requires standardized MQTT topic routing, real-time geolocation mapping, and automated route export for sanitation trucks.

---

## 1. Multi-Bin MQTT Topic Architecture

Every deployed ESP32 bin is flashed with a unique `BIN_ID` (`node1`, `node2`, `node3`, ...) and GPS coordinates (`BIN_LAT`, `BIN_LON`) in [firmware/main.ino](../firmware/main.ino):

| Topic Pattern | Example | Purpose |
| :--- | :--- | :--- |
| `smartbin/{id}/data` | `smartbin/node1/data`, `smartbin/node2/data` | Periodic JSON telemetry (`id`, `level`, `temp`, `hum`, `gas`, `distance`, `battery`, `lat`, `lon`, `status`) |
| `smartbin/{id}/alert` | `smartbin/node1/alert` | Threshold overflow alert (`"Bin Full!"`) |
| `smartbin/+/data` *(Wildcard)* | Subscribed by Cloud Dashboard & Node-RED | Automatically receives telemetry from **all** bins in the city/campus without adding new nodes |

### Sample Multi-Bin JSON Payload (`smartbin/node1/data`)

```json
{
  "id": "node1",
  "level": 88.0,
  "temp": 29.4,
  "hum": 64.0,
  "gas": 2350,
  "distance": 3.6,
  "battery": 88,
  "lat": 12.9716,
  "lon": 77.5946,
  "status": "FULL"
}
```

---

## 2. Node-RED Geolocation Map Visualization (`worldmap`)

The flow in [docs/nodered-flow.json](nodered-flow.json) includes a multi-bin **Worldmap** branch using `node-red-contrib-web-worldmap`:

1. **Install Worldmap Palette:** In Node-RED, open **Menu → Manage Palette → Install** and install `node-red-contrib-web-worldmap`.
2. **Wildcard MQTT Input:** `mqtt in` subscribes to `smartbin/+/data` → passes into a `json` parser node.
3. **Map Marker Function Node:** Converts each bin's payload into a color-coded geolocation marker:

```javascript
// Extract bin ID from payload or MQTT topic (smartbin/{id}/data)
const topicParts = (msg.topic || "").split("/");
const binId = msg.payload.id || topicParts[1] || "node1";
const level = Number(msg.payload.level || 0);

// Color-code marker by fill level
let iconColor = "green";     // < 50% Empty
let status = "EMPTY";
if (level > 80) {
    iconColor = "red";       // > 80% Full (Priority Pickup)
    status = "FULL";
} else if (level >= 50) {
    iconColor = "orange";    // 50% - 80% Half-Full
    status = "HALF-FULL";
}

msg.payload = {
    name: `SmartBin ${binId}`,
    lat: Number(msg.payload.lat || 12.9716),
    lon: Number(msg.payload.lon || 77.5946),
    icon: "trash",
    iconColor: iconColor,
    layer: "Smart Waste Bins",
    popup: `<b>${binId}</b><br/>Fill: ${level.toFixed(1)}% (${status})<br/>Temp: ${msg.payload.temp || 0}°C`
};
return msg;
```

4. **View Live Map:** Deploy the flow and open `http://localhost:1880/worldmap` to view all bins plotted with live **Green (< 50%)**, **Yellow/Orange (50–80%)**, and **Red (> 80%)** markers.

---

## 3. Live Web Dashboard Map & Route Export (GIS / Google Maps)

The standalone dashboard ([dashboard/index.html](../dashboard/index.html)) also includes an interactive **Leaflet / OpenStreetMap City Map** with zero installation:

- **Marker Color Rules:**
  - 🟢 **Green (`< 50%`):** Empty — skip on current truck route.
  - 🟡 **Yellow (`50% – 80%`):** Half-Full — monitor or include if en route.
  - 🔴 **Red (`> 80%`):** Full — mandatory priority stop.
- **Google Maps Route Export:** Click **🗺️ Open Optimized Route in Google Maps** to filter priority bins (`> 80%`, or `>= 50%` if none are full), sort stops using nearest-neighbor ordering from the sanitation depot, and launch a turn-by-turn multi-stop Google Maps route (`https://www.google.com/maps/dir/...`).
- **GIS GeoJSON Export:** Click **📥 Export GeoJSON (GIS)** to download `smartbins-route.geojson` containing all bin coordinates, fill percentages, statuses, and pickup priorities for direct import into **QGIS**, **ArcGIS**, or **Google Earth**.
