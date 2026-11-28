/*
 * ============================================================
 *  Smart AgroSense - Smart Irrigation Monitoring System
 * ============================================================
 *  Board   : ESP32 Dev Module
 *  Sensor  : Soil Moisture (Analog) on GPIO 33
 *  Relay   : Pump control on GPIO 4 (active-LOW)
 *  Display : 16x2 LCD with I2C (address 0x27)
 *  IoT     : Blynk
 *              V0 -> Soil moisture (%)
 *              V1 -> Pump ON/OFF (manual override)
 *
 *  IMPORTANT:
 *  ----------
 *  1. Copy "secrets.example.h" to "secrets.h" and fill in
 *     your Wi-Fi and Blynk credentials.
 *  2. Never commit "secrets.h" to GitHub.
 * ============================================================
 */

#include "secrets.h"          // must be included BEFORE Blynk headers

#include <Wire.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <LiquidCrystal_I2C.h>
#include <BlynkSimpleEsp32.h>

// ---------- Pin definitions ----------
#define SENSOR_PIN   33
#define RELAY_PIN     4

// ---------- Pump / relay logic ----------
// Most 5V relay modules are active-LOW:
//   LOW  -> relay energised -> pump ON
//   HIGH -> relay idle       -> pump OFF
// If your relay is active-HIGH, swap these two macros.
#define RELAY_ON    LOW
#define RELAY_OFF   HIGH

// ---------- Moisture thresholds (%) ----------
#define MOISTURE_DRY_THRESHOLD    30   // pump ON  when moisture < 30
#define MOISTURE_WET_THRESHOLD    60   // pump OFF when moisture >= 60
#define MOISTURE_RESET_THRESHOLD  40   // clears manual-stop when >= 40

// ---------- LCD ----------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------- State ----------
bool motorState   = false;   // true = pump ON
bool manualStop   = false;   // true = user pressed STOP on Blynk
int  lastMoisture = -1;      // to avoid redundant Blynk writes
int  lastV1State  = -1;      // last V1 value sent to Blynk

// ============================================================
//  Helpers
// ============================================================

// Physically drive the relay. Does NOT write to Blynk.
void applyMotor(bool on)
{
    motorState = on;
    digitalWrite(RELAY_PIN, on ? RELAY_ON : RELAY_OFF);
}

// Push the current pump state to Blynk only if it changed.
void syncBlynkMotor()
{
    int v = motorState ? 1 : 0;
    if (v != lastV1State)
    {
        Blynk.virtualWrite(V1, v);
        lastV1State = v;
    }
}

// Refresh the 16x2 LCD. Strings are padded to 16 chars so no
// leftover characters remain when the text length changes.
void updateLCD(int moisture)
{
    char line0[17];
    char line1[17];

    snprintf(line0, sizeof(line0), "Moisture: %3d%% ", moisture);
    snprintf(line1, sizeof(line1), "Motor: %-8s", motorState ? "ON" : "OFF");

    lcd.setCursor(0, 0);
    lcd.print(line0);
    lcd.setCursor(0, 1);
    lcd.print(line1);
}

// ============================================================
//  Soil reading + irrigation logic
// ============================================================
void readSoilAndControl()
{
    int raw = analogRead(SENSOR_PIN);
    int moisture = map(raw, 4095, 0, 0, 100);   // calibrate if needed
    moisture = constrain(moisture, 0, 100);

    // Send to Blynk only if value changed
    if (moisture != lastMoisture)
    {
        Blynk.virtualWrite(V0, moisture);
        lastMoisture = moisture;
    }

    if (moisture >= MOISTURE_WET_THRESHOLD)
    {
        // Soil is wet enough -> force OFF, clear manual stop
        manualStop = false;
        applyMotor(false);
    }
    else if (moisture < MOISTURE_DRY_THRESHOLD)
    {
        // Soil is dry -> pump ON unless the user manually stopped it
        if (!manualStop)
            applyMotor(true);
        else
            applyMotor(false);
    }
    else
    {
        // 30% .. 59% -> keep current state
        // Reset the manual-stop latch once soil recovers above 40%
        if (moisture >= MOISTURE_RESET_THRESHOLD)
            manualStop = false;
    }

    syncBlynkMotor();

    Serial.printf("Raw: %4d | Moisture: %3d%% | Motor: %s%s\n",
                  raw, moisture,
                  motorState ? "ON" : "OFF",
                  manualStop ? " (manual stop)" : "");

    updateLCD(moisture);
}

// ============================================================
//  Blynk: manual pump control (V1)
// ============================================================
BLYNK_WRITE(V1)
{
    int state = param.asInt();

    if (state == 1)
    {
        manualStop = false;
        applyMotor(true);
        Serial.println("Manual: Motor ON (from Blynk)");
    }
    else
    {
        manualStop = true;
        applyMotor(false);
        Serial.println("Manual: Motor OFF (from Blynk)");
    }

    lastV1State = state;     // remember the value we just received
    updateLCD(lastMoisture >= 0 ? lastMoisture : 0);
}

// ============================================================
//  Blynk connection callback: push current state to app on connect
// ============================================================
BLYNK_CONNECTED()
{
    Blynk.syncVirtual(V1);   // re-apply last button state
    if (lastMoisture >= 0)
        Blynk.virtualWrite(V0, lastMoisture);
    Blynk.virtualWrite(V1, motorState ? 1 : 0);
    lastV1State = motorState ? 1 : 0;
}

// ============================================================
//  setup()
// ============================================================
void setup()
{
    Serial.begin(115200);
    delay(200);
    Serial.println("\n=== Smart AgroSense booting ===");

    // Relay
    pinMode(RELAY_PIN, OUTPUT);
    digitalWrite(RELAY_PIN, RELAY_OFF);
    motorState = false;

    // LCD
    Wire.begin();
    lcd.init();
    lcd.backlight();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Smart AgroSense");
    lcd.setCursor(0, 1);
    lcd.print("Connecting...");

    // Wi-Fi with timeout so the system keeps running even offline
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    Serial.print("Wi-Fi connecting");
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000)
    {
        Serial.print(".");
        delay(250);
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.print("Wi-Fi OK, IP: ");
        Serial.println(WiFi.localIP());
    }
    else
    {
        Serial.println("Wi-Fi failed -> offline mode");
    }

    // Blynk (non-blocking config; connects if Wi-Fi is up)
    Blynk.config(BLYNK_AUTH_TOKEN);
    if (WiFi.status() == WL_CONNECTED)
        Blynk.connect(5000);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("System Ready");
    lcd.setCursor(0, 1);
    lcd.print("Motor: OFF");
    delay(1500);
    lcd.clear();
}

// ============================================================
//  loop()
// ============================================================
void loop()
{
    Blynk.run();
    readSoilAndControl();
    delay(500);
}
