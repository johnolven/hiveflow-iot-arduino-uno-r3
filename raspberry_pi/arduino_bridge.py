#!/usr/bin/env python3
"""
============================================================
ARDUINO → WEBHOOK BRIDGE
============================================================

Author: John Olven
Project: HiveFlow IoT Demo

This script runs on a Raspberry Pi (or any PC) connected
to the Arduino via USB. It reads JSON data from Serial and sends
it to a HiveFlow webhook.

Usage:
  1. Connect the Arduino via USB
  2. Edit WEBHOOK_URL with your HiveFlow URL
  3. Edit PUERTO_SERIAL if necessary
  4. Execute: python3 arduino_bridge.py

Typical ports:
  - Raspberry Pi: /dev/ttyACM0
  - Mac: /dev/cu.usbmodem14101
  - Windows: COM3
  - Linux: /dev/ttyUSB0

============================================================
"""

import serial
import serial.tools.list_ports
import requests
import json
import time
import sys
import os

# ==================== CONFIGURATION ====================

# HiveFlow webhook URL - CHANGE THIS
WEBHOOK_URL = os.environ.get(
    "WEBHOOK_URL",
    "https://api.hiveflow.ai/api/triggers/flow/TU_FLOW_ID/TU_TOKEN"
)

# Arduino serial port
PUERTO_SERIAL = os.environ.get("PUERTO_SERIAL", "/dev/ttyACM0")

# Baud rate (must match Serial.begin() in Arduino)
BAUD_RATE = 9600

# ==================== FUNCTIONS ====================

def listar_puertos():
    """List all available serial ports"""
    puertos = serial.tools.list_ports.comports()
    print("\n📡 Available serial ports:")
    print("-" * 40)
    for puerto in puertos:
        print(f"  {puerto.device} - {puerto.description}")
    print("-" * 40)
    return [p.device for p in puertos]

def conectar_arduino(puerto, baud, reintentos=5):
    """Try to connect to Arduino with retries"""
    for intento in range(reintentos):
        try:
            arduino = serial.Serial(puerto, baud, timeout=1)
            time.sleep(2)  # Wait for Arduino to restart
            print(f"✅ Connected to {puerto}")
            return arduino
        except serial.SerialException as e:
            print(f"⏳ Attempt {intento + 1}/{reintentos} - Waiting for Arduino...")
            time.sleep(5)

    print(f"❌ Could not connect to {puerto} after {reintentos} attempts")
    return None

def enviar_webhook(datos):
    """Send data to webhook"""
    try:
        response = requests.post(
            WEBHOOK_URL,
            json=datos,
            headers={"Content-Type": "application/json"},
            timeout=10
        )
        return response.status_code
    except requests.exceptions.RequestException as e:
        print(f"❌ Webhook error: {e}")
        return None

def procesar_linea(linea):
    """Process a Serial line and extract JSON if present"""
    if linea.startswith("JSON:"):
        try:
            json_str = linea[5:]  # Remove "JSON:" from beginning
            datos = json.loads(json_str)
            return datos
        except json.JSONDecodeError as e:
            print(f"⚠️ JSON parsing error: {e}")
    return None

def detectar_puerto_arduino(puertos_disponibles):
    """Try to automatically detect Arduino port"""
    patrones = ["ttyacm", "ttyusb", "usbmodem", "usbserial"]
    for puerto in puertos_disponibles:
        for patron in patrones:
            if patron in puerto.lower():
                return puerto
    return None

# ==================== MAIN ====================

def main():
    puerto_a_usar = PUERTO_SERIAL

    print("=" * 50)
    print("🔌 Arduino → Webhook Bridge")
    print("=" * 50)
    print(f"📡 Webhook: {WEBHOOK_URL[:50]}...")
    print(f"🔌 Configured port: {PUERTO_SERIAL}")

    # List available ports
    puertos_disponibles = listar_puertos()

    # Check if configured port exists
    if puerto_a_usar not in puertos_disponibles:
        print(f"\n⚠️ Port '{puerto_a_usar}' not found.")

        # Try to detect Arduino automatically
        puerto_detectado = detectar_puerto_arduino(puertos_disponibles)

        if puerto_detectado:
            print(f"💡 Arduino detected at: {puerto_detectado}")
            puerto_a_usar = puerto_detectado
        else:
            print("❌ Arduino not found. Checking every 10 seconds...")
            while True:
                time.sleep(10)
                puertos_disponibles = [p.device for p in serial.tools.list_ports.comports()]
                puerto_detectado = detectar_puerto_arduino(puertos_disponibles)
                if puerto_detectado:
                    puerto_a_usar = puerto_detectado
                    print(f"✅ Arduino detected at: {puerto_a_usar}")
                    break

    # Connect to Arduino
    print(f"\n🔌 Connecting to {puerto_a_usar}...")
    arduino = conectar_arduino(puerto_a_usar, BAUD_RATE, reintentos=10)

    if not arduino:
        print("❌ Could not connect. Restarting in 30 seconds...")
        time.sleep(30)
        return main()  # Retry

    print("\n" + "=" * 50)
    print("📊 Listening for Arduino data...")
    print("   Press Ctrl+C to stop")
    print("=" * 50 + "\n")

    contador_envios = 0
    errores_consecutivos = 0

    try:
        while True:
            try:
                # Read Serial line
                if arduino.in_waiting > 0:
                    linea = arduino.readline().decode('utf-8', errors='ignore').strip()

                    if linea:
                        # Show all lines for debugging
                        print(f"📥 {linea}")

                        # Process if it's JSON
                        datos = procesar_linea(linea)

                        if datos:
                            # Add metadata
                            datos['timestamp'] = time.strftime("%Y-%m-%d %H:%M:%S")
                            datos['hostname'] = os.uname().nodename

                            # Send to webhook
                            status = enviar_webhook(datos)

                            if status:
                                contador_envios += 1
                                errores_consecutivos = 0
                                print(f"✅ Sent #{contador_envios} - HTTP {status}")
                            else:
                                errores_consecutivos += 1

                            print()

                time.sleep(0.1)

            except serial.SerialException as e:
                print(f"❌ Serial error: {e}")
                print("🔄 Reconnecting in 5 seconds...")
                time.sleep(5)
                arduino = conectar_arduino(puerto_a_usar, BAUD_RATE)
                if not arduino:
                    return main()

    except KeyboardInterrupt:
        print("\n\n🛑 Stopped by user")
        print(f"📊 Total successful sends: {contador_envios}")

    finally:
        if arduino:
            arduino.close()
            print("🔌 Serial port closed")

if __name__ == "__main__":
    main()
