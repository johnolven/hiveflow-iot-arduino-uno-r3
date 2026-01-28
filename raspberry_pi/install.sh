#!/bin/bash
# ============================================================
# Installation script for Raspberry Pi
# Arduino → Webhook Bridge
# ============================================================

set -e

echo "=================================================="
echo "🔧 Installing Arduino Webhook Bridge"
echo "=================================================="

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Variables
INSTALL_DIR="$HOME/arduino_bridge"
SERVICE_NAME="arduino-bridge"

# 1. Update system
echo -e "\n${YELLOW}📦 Updating system...${NC}"
sudo apt update

# 2. Install dependencies
echo -e "\n${YELLOW}📦 Installing dependencies...${NC}"
sudo apt install -y python3 python3-pip python3-serial

# 3. Install Python packages
echo -e "\n${YELLOW}🐍 Installing Python packages...${NC}"
pip3 install requests pyserial --break-system-packages 2>/dev/null || pip3 install requests pyserial

# 4. Create directory
echo -e "\n${YELLOW}📁 Creating directory...${NC}"
mkdir -p "$INSTALL_DIR"

# 5. Copy script
echo -e "\n${YELLOW}📄 Copying script...${NC}"
cp arduino_bridge.py "$INSTALL_DIR/"
chmod +x "$INSTALL_DIR/arduino_bridge.py"

# 6. Configure webhook URL
echo -e "\n${YELLOW}🔗 Webhook Configuration${NC}"
read -p "Enter your WEBHOOK_URL (or press Enter to configure later): " webhook_url

if [ -n "$webhook_url" ]; then
    sed -i "s|https://api.hiveflow.ai/api/triggers/flow/TU_FLOW_ID/TU_TOKEN|$webhook_url|g" "$INSTALL_DIR/arduino_bridge.py"
    echo -e "${GREEN}✅ Webhook configured${NC}"
fi

# 7. Detect serial port
echo -e "\n${YELLOW}🔌 Detecting Arduino...${NC}"
if [ -e /dev/ttyACM0 ]; then
    PUERTO="/dev/ttyACM0"
elif [ -e /dev/ttyUSB0 ]; then
    PUERTO="/dev/ttyUSB0"
else
    PUERTO="/dev/ttyACM0"
    echo -e "${YELLOW}⚠️ Arduino not detected. Using default port: $PUERTO${NC}"
fi
echo -e "${GREEN}✅ Port: $PUERTO${NC}"

# 8. Add user to dialout group
echo -e "\n${YELLOW}👤 Configuring permissions...${NC}"
sudo usermod -a -G dialout $USER

# 9. Create systemd service
echo -e "\n${YELLOW}⚙️ Creating systemd service...${NC}"
sudo tee /etc/systemd/system/${SERVICE_NAME}.service > /dev/null << EOF
[Unit]
Description=Arduino Webhook Bridge - HiveFlow IoT
After=network.target

[Service]
Type=simple
ExecStart=/usr/bin/python3 ${INSTALL_DIR}/arduino_bridge.py
WorkingDirectory=${INSTALL_DIR}
User=$USER
Group=dialout
Environment="PUERTO_SERIAL=${PUERTO}"
Restart=always
RestartSec=10
StandardOutput=journal
StandardError=journal

[Install]
WantedBy=multi-user.target
EOF

# 10. Enable service
echo -e "\n${YELLOW}🚀 Enabling service...${NC}"
sudo systemctl daemon-reload
sudo systemctl enable ${SERVICE_NAME}

# 11. Summary
echo -e "\n${GREEN}=================================================="
echo "✅ Installation completed!"
echo "==================================================${NC}"
echo ""
echo "Files installed in: $INSTALL_DIR"
echo "Serial port: $PUERTO"
echo ""
echo -e "${YELLOW}Useful commands:${NC}"
echo "  sudo systemctl start arduino-bridge    # Start"
echo "  sudo systemctl stop arduino-bridge     # Stop"
echo "  sudo systemctl restart arduino-bridge  # Restart"
echo "  sudo systemctl status arduino-bridge   # View status"
echo "  journalctl -u arduino-bridge -f        # View logs"
echo ""
echo -e "${YELLOW}To start now:${NC}"
echo "  sudo systemctl start arduino-bridge"
echo ""
echo -e "${YELLOW}To edit the webhook URL:${NC}"
echo "  nano $INSTALL_DIR/arduino_bridge.py"
echo ""
