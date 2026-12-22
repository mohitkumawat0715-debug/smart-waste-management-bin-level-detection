# AWS IoT Core Enterprise Architecture (Advanced Cloud Version)

While **HiveMQ + ThingSpeak** is ideal for prototyping and small-scale pilots, city-wide deployments with thousands of smart bins require enterprise-grade security, serverless auto-scaling, and automated fleet routing. This document outlines the **AWS IoT Core** production architecture.

---

## End-to-End AWS Pipeline

```mermaid
flowchart LR
    ESP["ESP32 Smart Bin<br/>(HC-SR04 + MQ-135 + DHT11)<br/>X.509 mTLS over MQTT"]
    IOT["AWS IoT Core<br/>(MQTT Broker &<br/>IoT Rules Engine)"]
    LMB["AWS Lambda<br/>(Data Validation,<br/>Fill-Rate & Time-to-Full)"]
    DDB["Amazon DynamoDB<br/>(Bin State &<br/>Time-Series History)"]
    SNS["Amazon SNS /<br/>Route Engine<br/>(SMS, Push & Route Alerts)"]
    APP["Municipal Staff<br/>Mobile App &<br/>Fleet Dispatch UI"]

    ESP -->|"TLS 1.2 / Port 8883<br/>smartbin/{id}/data"| IOT
    IOT -->|"IoT SQL Rule"| LMB
    LMB -->|"Store Telemetry &<br/>Predictions"| DDB
    LMB -->|"Level > 80% or<br/>Time-to-Full < 2h"| SNS
    SNS --> APP
```

---

## Component Breakdown

| Stage | AWS Service | Role in Smart Waste Management |
| :--- | :--- | :--- |
| **1. Edge Device** | **ESP32** | Connects securely over **MQTT over TLS (Port 8883)** using per-device **X.509 client certificates** (mutual TLS authentication). |
| **2. Ingestion & Routing** | **AWS IoT Core** | Managed serverless MQTT broker supporting millions of concurrent bins. **IoT Rules Engine** filters incoming JSON payloads (`SELECT * FROM 'smartbin/+/data'`) and invokes Lambda automatically. |
| **3. Serverless Analytics** | **AWS Lambda** | Stateless Python/Node.js function that validates readings, calculates **Fill Rate (%/hr)** and **Estimated Time-to-Full**, and checks overflow or toxic gas thresholds. |
| **4. Cloud Storage** | **Amazon DynamoDB** | NoSQL database storing latest bin status (`Partition Key: binId`, `Sort Key: timestamp`) with TTL policies for historical analytics and route planning queries. |
| **5. Route Alerts** | **Amazon SNS / Location Service** | Sends real-time **SMS / Push / Email** alerts when a bin exceeds 80% fill or drops below 2 hours time-to-full, and feeds full-bin coordinates into a **Route Optimization** engine for collection trucks. |

---

## Why Upgrade from ThingSpeak to AWS IoT Core at Scale?

1. **Zero-Trust Device Security:** Individual X.509 certificates per bin prevent spoofing or unauthorized publishing (unlike public MQTT brokers).
2. **Fleet Management & OTA:** AWS IoT Device Management supports remote **Over-the-Air (OTA)** firmware updates and Device Shadows for offline/sleep-mode bins.
3. **Dynamic Route Optimization:** Combining DynamoDB bin fill states with **Amazon Location Service** lets sanitation crews service only bins predicted to overflow within the next shift, cutting fuel usage by up to 35%.
