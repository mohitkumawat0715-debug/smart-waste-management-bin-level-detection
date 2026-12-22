# Enclosure Design — Weatherproof IP65 Smart Bin Unit

To operate reliably outdoors in rain, heat, dust, and corrosive bin environments with minimal maintenance, the electronics are housed inside an **IP65-rated weatherproof plastic enclosure** mounted underneath the waste bin lid.

![Weatherproof IP65 Enclosure & Lid Mounting Diagram](../images/enclosure-diagram.png)

---

## Key Mechanical & Environmental Protections

| Component | Design Specification | Purpose |
| :--- | :--- | :--- |
| **Main Housing** | **IP65 ABS / Polycarbonate Junction Box** (e.g., `150 × 100 × 70 mm`) | Protects the ESP32, TP4056 charger, 18650 battery, and wiring from dust, rain, and internal moisture |
| **Mounting Position** | Bolted / bracket-mounted **inside the top lid** (center) | Keeps electronics elevated away from waste and liquids while giving the ultrasonic sensor a clear vertical line of sight |
| **HC-SR04 Ultrasonic Cutout** | Transducers facing **straight downward** through sealed cutout | Measures direct distance to the waste surface |
| **Acrylic Shield & Foam Collar** | Clear **2 mm acrylic splash bezel** + **acoustic foam ring** around HC-SR04 | Protects the ultrasonic PCB from condensation/dust while preventing false side-wall echoes |
| **Sensor Vent Holes + Mesh** | Side/bottom vent slots covered with **fine stainless/nylon insect mesh** | Allows ambient air, humidity, and gases to reach **DHT11** & **MQ-135** while blocking insects, flies, and debris |
| **Waterproof Cable Glands** | **PG7 IP68 nylon cable glands** with rubber gasket | Seals the 5V solar panel power cable passing through the bin lid into the IP65 box |

---

## Mounting Cross-Section (ASCII Reference)

```text
                ┌───────────────────────────┐
                │   5V 1W Solar Panel       │  (Mounted on top of bin lid, angled for sun)
                └─────────────┬─────────────┘
                              │  PG7 Waterproof Cable Gland
    ══════════════════════════╪══════════════════════════  <-- Bin Lid
                   ┌──────────┴──────────┐
                   │   IP65 Plastic Box  │
                   │  [TP4056] [18650]   │
                   │  [ESP32]  [Divider] │
      Insect Mesh  │                     │  Insect Mesh
      Vent (DHT11) ▒   ┌─────────────┐   ▒  Vent (MQ-135)
                   └───┤   HC-SR04   ├───┘
                       └─┬──┬───┬──┬─┘
                      Acrylic Shield + Foam
                           │  │  │
                        (Ultrasonic Waves)
                              ▼
                        Waste Surface
```

---

## Maintenance & Field Durability Tips

- **Silica Gel Pack:** Place a small desiccant packet inside the IP65 enclosure to absorb residual condensation during day/night temperature swings.
- **Conformal Coating:** Optionally apply a thin layer of silicone conformal coating to the ESP32 and HC-SR04 solder joints (excluding transducer faces and sensor elements) for extra corrosion resistance against ammonia/sulfide bin gases.
- **Lid Hinge Clearance:** Route the solar panel cable near the bin lid's rear hinge with a small strain-relief loop so opening and closing the lid never pinches the wire.
