/*
 * ============================================================
 * TEMPERATURE MONITORING SYSTEM WITH WEBHOOK
 * ============================================================
 *
 * Author: John Olven
 * Project: HiveFlow IoT Demo
 *
 * Components:
 *   - Arduino UNO R3
 *   - LCD TC1602A-21T(3)3 (16x2 non-I2C)
 *   - HW-507 (DHT11 Sensor - Temp and Humidity)
 *   - HW-503 (Temperature sensor with thermistor)
 *   - HW-478 (RGB LED SMD 5050 - Common cathode)
 *
 * Operation:
 *   - Reads temperature and humidity from DHT11
 *   - Displays data on LCD
 *   - Green LED = Normal, Red LED = Alert
 *   - Sends JSON via Serial for webhook every 5 seconds
 *
 * Connections:
 *   LCD: RS→D12, E→D11, D4→D5, D5→D4, D6→D3, D7→D2
 *   DHT11 (HW-507): S→D7, +→5V, -→GND
 *   Thermistor (HW-503): S→A0, +→5V, -→GND
 *   RGB LED (HW-478): R→D9, G→D10, B→D6, -→GND (with R220Ω)
 *
 * ============================================================
 */

// ==================== LIBRARIES ====================
#include <LiquidCrystal.h>
#include <DHT.h>

// ==================== PIN CONFIGURATION ====================

// LCD TC1602A (direct connection without I2C)
const int LCD_RS = 12;
const int LCD_E  = 11;
const int LCD_D4 = 5;
const int LCD_D5 = 4;
const int LCD_D6 = 3;
const int LCD_D7 = 2;

// HW-507 (DHT11)
const int DHT_PIN = 7;
#define DHT_TYPE DHT11

// HW-503 (Thermistor)
const int HW503_ANALOG_PIN = A0;

// HW-478 (RGB LED - Common cathode)
const int LED_RED   = 9;
const int LED_GREEN = 10;
const int LED_BLUE  = 6;

// ==================== CONFIGURATION ====================
const float TEMP_UMBRAL = 28.0;              // Alert threshold (°C)
const unsigned long INTERVALO_LECTURA = 2000; // Read sensors every 2s
const unsigned long INTERVALO_WEBHOOK = 5000; // Send JSON every 5s

// ==================== OBJECTS ====================
LiquidCrystal lcd(LCD_RS, LCD_E, LCD_D4, LCD_D5, LCD_D6, LCD_D7);
DHT dht(DHT_PIN, DHT_TYPE);

// ==================== VARIABLES ====================
unsigned long ultimaLectura = 0;
unsigned long ultimoWebhook = 0;
float temperatura = 0;
float humedad = 0;
float tempHW503 = 0;
bool alertaActiva = false;

// Custom characters
byte grado[8] = {
  0b00110, 0b01001, 0b01001, 0b00110,
  0b00000, 0b00000, 0b00000, 0b00000
};

byte termometro[8] = {
  0b00100, 0b01010, 0b01010, 0b01010,
  0b01010, 0b10001, 0b10001, 0b01110
};

// ==================== LED FUNCTIONS ====================
void setColorRGB(int r, int g, int b) {
  analogWrite(LED_RED, r);
  analogWrite(LED_GREEN, g);
  analogWrite(LED_BLUE, b);
}

void ledRojo()     { setColorRGB(255, 0, 0); }
void ledVerde()    { setColorRGB(0, 255, 0); }
void ledAzul()     { setColorRGB(0, 0, 255); }
void ledAmarillo() { setColorRGB(255, 255, 0); }
void ledApagado()  { setColorRGB(0, 0, 0); }

// ==================== SENSOR FUNCTIONS ====================
float leerTempHW503() {
  int valorAnalogico = analogRead(HW503_ANALOG_PIN);
  float voltaje = valorAnalogico * (5.0 / 1023.0);
  float resistencia = (5.0 * 10000.0 / voltaje) - 10000.0;
  float tempKelvin = 1.0 / (1.0 / 298.15 + (1.0 / 3950.0) * log(resistencia / 10000.0));
  return tempKelvin - 273.15;
}

// ==================== LCD FUNCTION ====================
void mostrarEnLCD(float temp, float hum, bool alerta) {
  lcd.clear();

  if (alerta) {
    lcd.setCursor(0, 0);
    lcd.print("!! ALERT !!");
    lcd.setCursor(0, 1);
    lcd.print("Temp:");
    lcd.print(temp, 1);
    lcd.write(byte(0));
    lcd.print("C");
  } else {
    lcd.setCursor(0, 0);
    lcd.write(byte(1));
    lcd.print(" T:");
    lcd.print(temp, 1);
    lcd.write(byte(0));
    lcd.print("C");

    lcd.setCursor(0, 1);
    lcd.print("H:");
    lcd.print(hum, 0);
    lcd.print("% ");
    lcd.setCursor(10, 1);
    lcd.print("[OK]");
  }
}

// ==================== WEBHOOK JSON FUNCTION ====================
void enviarJSON() {
  Serial.print("JSON:{");
  Serial.print("\"temperatura\":");
  Serial.print(temperatura, 2);
  Serial.print(",\"humedad\":");
  Serial.print(humedad, 2);
  Serial.print(",\"tempHW503\":");
  Serial.print(tempHW503, 2);
  Serial.print(",\"alerta\":");
  Serial.print(alertaActiva ? "true" : "false");
  Serial.print(",\"umbral\":");
  Serial.print(TEMP_UMBRAL, 1);
  Serial.print(",\"dispositivo\":\"Arduino-UNO-R3\"");
  Serial.println("}");
}

// ==================== SETUP ====================
void setup() {
  Serial.begin(9600);
  Serial.println("=================================");
  Serial.println("Monitoring System + Webhook");
  Serial.println("=================================");

  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);
  ledApagado();

  lcd.begin(16, 2);
  lcd.createChar(0, grado);
  lcd.createChar(1, termometro);

  lcd.setCursor(0, 0);
  lcd.print("Starting...");
  lcd.setCursor(0, 1);
  lcd.print("Monitor System");

  ledAmarillo();
  dht.begin();
  delay(2000);

  lcd.clear();
  ledVerde();

  Serial.println("System ready!");
  Serial.print("Threshold: ");
  Serial.print(TEMP_UMBRAL);
  Serial.println(" C");
  Serial.println("---------------------------------");
}

// ==================== LOOP ====================
void loop() {
  unsigned long ahora = millis();

  // Read sensors every INTERVALO_LECTURA
  if (ahora - ultimaLectura >= INTERVALO_LECTURA) {
    ultimaLectura = ahora;

    temperatura = dht.readTemperature();
    humedad = dht.readHumidity();
    tempHW503 = leerTempHW503();

    if (isnan(temperatura) || isnan(humedad)) {
      Serial.println("Error: DHT11 Sensor");
      ledAzul();
      return;
    }

    // Evaluate alert
    alertaActiva = (temperatura >= TEMP_UMBRAL);

    if (alertaActiva) {
      ledRojo();
    } else {
      ledVerde();
    }

    // Display on LCD
    mostrarEnLCD(temperatura, humedad, alertaActiva);

    // Debug
    Serial.print("Temp: ");
    Serial.print(temperatura);
    Serial.print("C | Hum: ");
    Serial.print(humedad);
    Serial.print("% | Status: ");
    Serial.println(alertaActiva ? "ALERT" : "Normal");
  }

  // Send JSON for webhook every INTERVALO_WEBHOOK
  if (ahora - ultimoWebhook >= INTERVALO_WEBHOOK) {
    ultimoWebhook = ahora;
    enviarJSON();
  }

  // Blinking on alert
  if (alertaActiva) {
    static unsigned long ultimoParpadeo = 0;
    static bool ledOn = true;

    if (ahora - ultimoParpadeo > 500) {
      ultimoParpadeo = ahora;
      ledOn = !ledOn;
      if (ledOn) ledRojo();
      else setColorRGB(100, 0, 0);
    }
  }
}
