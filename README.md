# 🌡️ Arduino Temperature Monitor + Webhook

Temperature monitoring system with Arduino UNO R3 that sends data to [HiveFlow](https://hiveflow.ai) webhooks through a Raspberry Pi.

![License](https://img.shields.io/badge/license-MIT-blue.svg)
![Arduino](https://img.shields.io/badge/Arduino-UNO%20R3-00979D?logo=arduino)
![Raspberry Pi](https://img.shields.io/badge/Raspberry%20Pi-3%2F4%2F5-C51A4A?logo=raspberrypi)

## 📋 Description

This project allows you to:
- Monitor temperature and humidity with DHT11 and thermistor sensors
- Display real-time data on a 16x2 LCD
- Show visual alerts with RGB LED
- Send JSON data to webhooks every 5 seconds
- Integrate with HiveFlow automation flows

## 📸 Demo

![Arduino Temperature Monitor Demo](images/demo.jpeg)

*Complete setup with Arduino UNO R3, LCD display, sensors, and RGB LED*

## 🔧 Required Hardware

| Component | Model | Description |
|------------|--------|-------------|
| Microcontroller | Arduino UNO R3 | Main board |
| Display | LCD TC1602A | 16x2 characters (non-I2C) |
| Temp/Hum Sensor | HW-507 (DHT11) | Digital temperature and humidity |
| Temp Sensor | HW-503 | Analog thermistor |
| LED | HW-478 (RGB SMD 5050) | Visual indicator (common cathode) |
| Computer | Raspberry Pi 3/4/5 | Serial → Webhook Bridge |
| Resistors | 220Ω x3 | For RGB LED |
| Cable | USB A-B | Arduino ↔ Raspberry Pi |

## 📊 Architecture

```
┌─────────────────┐      USB       ┌─────────────────┐     WiFi      ┌─────────────┐
│  Arduino UNO    │◄──────────────►│  Raspberry Pi   │◄─────────────►│  HiveFlow   │
│                 │   Serial JSON  │                 │   HTTP POST   │  Webhook    │
│  • DHT11        │                │  • Python       │               │             │
│  • Thermistor   │                │  • Auto-start   │               │  Trigger    │
│  • LCD 16x2     │                │  • Reconnect    │               │  → Flow     │
│  • RGB LED      │                │                 │               │  → Action   │
└─────────────────┘                └─────────────────┘               └─────────────┘
```

## 🖼️ Hardware Setup

<div align="center">

![Hardware Components](images/demo2.jpeg)

*Wiring and component layout*

![LCD Display in Action](images/demo3.jpeg)

*LCD showing real-time temperature and humidity readings*

</div>

## 🔌 Wiring Diagram

### LCD TC1602A (16x2)
| LCD Pin | Connection |
|---------|----------|
| VSS (1) | GND |
| VDD (2) | 5V |
| V0 (3) | GND or 10K potentiometer |
| RS (4) | Arduino D12 |
| RW (5) | GND |
| E (6) | Arduino D11 |
| D4 (11) | Arduino D5 |
| D5 (12) | Arduino D4 |
| D6 (13) | Arduino D3 |
| D7 (14) | Arduino D2 |
| A (15) | 5V with R220Ω |
| K (16) | GND |

### Sensors
| Component | S Pin | + Pin | - Pin |
|------------|-------|-------|-------|
| HW-507 (DHT11) | D7 | 5V | GND |
| HW-503 (Thermistor) | A0 | 5V | GND |

### RGB LED (HW-478)
| LED Pin | Connection |
|---------|----------|
| R | D9 + R220Ω |
| G | D10 + R220Ω |
| B | D6 + R220Ω |
| - (cathode) | GND |

## 🚀 Installation

### 1. Arduino

1. Open Arduino IDE
2. Install **DHT sensor library** (Adafruit)
3. Open `arduino/arduino_temp_monitor.ino`
4. Connect the Arduino and upload the code

### 2. Raspberry Pi

**Option A: Automatic installation**
```bash
git clone https://github.com/YOUR_USERNAME/arduino-temp-webhook.git
cd arduino-temp-webhook/raspberry_pi
chmod +x install.sh
./install.sh
```

**Option B: Manual installation**
```bash
# Install dependencies
sudo apt update
sudo apt install python3 python3-pip python3-serial -y
pip3 install requests --break-system-packages

# Create directory
mkdir -p ~/arduino_bridge
cd ~/arduino_bridge

# Copy script
cp arduino_bridge.py ~/arduino_bridge/

# Edit webhook URL
nano ~/arduino_bridge/arduino_bridge.py
# Change WEBHOOK_URL to your HiveFlow URL

# Test
python3 arduino_bridge.py
```

### 3. Configure auto-start

```bash
# Create service
sudo nano /etc/systemd/system/arduino-bridge.service
```

Paste:
```ini
[Unit]
Description=Arduino Webhook Bridge
After=network.target

[Service]
ExecStart=/usr/bin/python3 /home/YOUR_USER/arduino_bridge/arduino_bridge.py
WorkingDirectory=/home/YOUR_USER/arduino_bridge
User=YOUR_USER
Restart=always
RestartSec=10

[Install]
WantedBy=multi-user.target
```

Enable:
```bash
sudo systemctl daemon-reload
sudo systemctl enable arduino-bridge
sudo systemctl start arduino-bridge
```

## 📡 JSON Format

The Arduino sends data every 5 seconds:

```json
{
  "temperatura": 25.50,
  "humedad": 60.00,
  "tempHW503": 24.80,
  "alerta": false,
  "umbral": 28.0,
  "dispositivo": "Arduino-UNO-R3",
  "timestamp": "2026-01-28 21:30:00",
  "hostname": "raspberry-pi"
}
```

## ⚙️ Configuration

### Change temperature threshold

In `arduino/arduino_temp_monitor.ino`:
```cpp
const float TEMP_UMBRAL = 28.0;  // Change value
```

### Change send interval

In `arduino/arduino_temp_monitor.ino`:
```cpp
const unsigned long INTERVALO_WEBHOOK = 5000;  // Milliseconds
```

### Configure webhook URL

In `raspberry_pi/arduino_bridge.py`:
```python
WEBHOOK_URL = "https://api.hiveflow.ai/api/triggers/flow/YOUR_FLOW/YOUR_TOKEN"
```

Or use environment variable:
```bash
export WEBHOOK_URL="https://your-webhook-url.com"
python3 arduino_bridge.py
```

## 🔍 Useful Commands

```bash
# View service status
sudo systemctl status arduino-bridge

# View real-time logs
journalctl -u arduino-bridge -f

# Restart service
sudo systemctl restart arduino-bridge

# Stop service
sudo systemctl stop arduino-bridge

# View Arduino port
ls /dev/ttyACM* /dev/ttyUSB*
```

## 🐛 Troubleshooting

### Garbage characters in Serial
- Verify that the baud rate is **9600** in Arduino IDE

### Port busy (Resource busy)
- Close the Arduino IDE Serial Monitor
- Only one program can use the serial port at a time

### Arduino not detected on Raspberry Pi
```bash
# Verify connection
lsusb
dmesg | tail -20

# Add user to dialout group
sudo usermod -a -G dialout $USER
# Restart session
```

### Webhook not responding
- Verify the webhook URL
- Test with `curl`:
```bash
curl -X POST https://your-webhook-url.com \
  -H "Content-Type: application/json" \
  -d '{"test": true}'
```

## 📁 Project Structure

```
arduino-temp-webhook/
├── arduino/
│   └── arduino_temp_monitor.ino    # Arduino code
├── raspberry_pi/
│   ├── arduino_bridge.py           # Python script
│   ├── arduino-bridge.service      # systemd service
│   └── install.sh                  # Installation script
├── docs/
│   └── WIRING.txt                  # Wiring diagram
├── README.md
└── LICENSE
```

## 🤝 Contributing

1. Fork the repository
2. Create a branch (`git checkout -b feature/new-feature`)
3. Commit your changes (`git commit -am 'Add new feature'`)
4. Push to the branch (`git push origin feature/new-feature`)
5. Open a Pull Request

## 📄 License

This project is under the MIT License - see the [LICENSE](LICENSE) file for more details.

## 👤 Author

**John Olven**
- GitHub: [@johnolven](https://github.com/johnolven)
- Project: [HiveFlow](https://hiveflow.ai)

---

⭐ If this project was useful to you, consider giving it a star on GitHub!
