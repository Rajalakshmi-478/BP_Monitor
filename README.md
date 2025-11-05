"# BP_Monitor" 
# 🩺 ESP32 BLE Blood Pressure Monitor (UDP Sender)

## 📘 Overview
This project connects an **ESP32** to a **Bluetooth Low Energy (BLE) Blood Pressure Monitor**.  
The ESP32 receives blood pressure readings from the BLE device and sends them as **JSON data via UDP** to a specified IP address on your Wi-Fi network.

---

## ⚙️ Hardware Required
- **ESP32 Development Board** (e.g., ESP32-S3, ESP32-WROOM)
- **BLE Blood Pressure Monitor** (supports GATT Blood Pressure Service)
- **Wi-Fi Network (2.4GHz)**
- **Push Button** connected to GPIO **21** (used as a restart button)
- **USB Cable** for power and uploading code

---

## 🔌 Connections

| Component        | ESP32 Pin | Description              |
|------------------|------------|---------------------------|
| BOOT Button      | GPIO 21    | Restart ESP32 (active LOW) |
| Wi-Fi Connection | -          | Wireless connection        |
| BLE              | -          | Wireless connection to monitor |

> No other connections are required.

---

## 🧠 Features
✅ Connects automatically to BLE Blood Pressure Monitor  
✅ Reads and decodes blood pressure measurement data  
✅ Converts the readings into JSON format  
✅ Sends the data via UDP to a server IP and port  
✅ Auto-reconnects Wi-Fi if disconnected  
✅ Pressing BOOT button restarts ESP32  

---

## 📡 Data Format

Example JSON data sent via UDP:
```json
[
  {
    "Device": "Device-1",
    "flag1": 0,
    "syst": 120,
    "diast": 80,
    "arter": 95,
    "year": 2025,
    "month": 11,
    "day": 5,
    "hour": 10,
    "minu": 45,
    "sec": 22,
    "puls": 72,
    "user": 1,
    "flag2": 0
  }
]
