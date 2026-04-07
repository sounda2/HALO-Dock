// Header Files
#include <Arduino.h>        // Standard arduino functions
#include "WifiModule.h"     // Handles WiFi connection and HTTP requests
#include "BLEModule.h"      // Handles BLE connection to wearable

// WiFi credentials
const char* WIFI_SSID = "MARS";
const char* WIFI_PASS = "12345678";

// Backend endpoints
const char* SERVER_URL_VITALS  = "http://192.168.137.1:8000/vitals";
const char* SERVER_URL_BATTERY = "http://192.168.137.1:8000/battery";

// BLE constants
const char* HALO_DEVICE_NAME = "HALO";

// Initialize modules
WifiModule wifiModule(WIFI_SSID, WIFI_PASS);
BLEModule bleModule(HALO_DEVICE_NAME);

// Shared 256-byte block
char jsonBuffer[256];

// Build and send vitals JSON to backend
void sendVitals() {
    // Get vitals from wearable
    uint8_t hr = bleModule.getHeartRate();
    int16_t temp = bleModule.getTemperature();
    // Store vitals in JSON
    snprintf(jsonBuffer, sizeof(jsonBuffer),
        "{\"heart_rate\":%d,"
        "\"temperature\":%.2f}",
        hr, temp / 100.0
    );
    // Send vitals to backend
    if (wifiModule.sendJson(SERVER_URL_VITALS, jsonBuffer)) {
        Serial.printf("Sent vitals | HR: %d | Temp: %.2f C\n", hr, temp / 100.0);
    }
}

// Build and send battery JSON to backend
void sendBattery() {
    // Get battery from wearable
    uint8_t batt = bleModule.getBatteryLevel();
    uint8_t charging = bleModule.getChargingStatus();
    // Store battery in JSON
    snprintf(jsonBuffer, sizeof(jsonBuffer),
        "{\"battery_level\":%d,"
        "\"is_charging\":%s}",
        batt, charging ? "true" : "false"
    );
    // Send battery to backend
    if (wifiModule.sendJson(SERVER_URL_BATTERY, jsonBuffer)) {
        Serial.printf("Sent battery | Level: %d%% | Charging: %s\n",
                       batt, charging ? "YES" : "NO");
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("=== HALO Dock ===");

    // Connect to WiFi
    wifiModule.begin();

    // Init BLE and connect to wearable
    bleModule.begin();

    // Keep scanning until we find and connect to the wearable
    while (!bleModule.isConnected()) {
        Serial.println("Searching for HALO wearable...");
        bleModule.scanAndConnect(5);

        if (!bleModule.isConnected()) {
            Serial.println("Retrying in 3 seconds...");
            delay(3000);
        }
    }

    Serial.println("=== Dock ready - forwarding data to backend ===");
}

void loop() {
    // If BLE disconnected, try to reconnect
    if (!bleModule.isConnected()) {
        Serial.println("Wearable disconnected - attempting reconnect...");
        bleModule.scanAndConnect(5);

        if (!bleModule.isConnected()) {
            delay(3000);    // Wait before retrying
            return;
        }
        Serial.println("Reconnected to wearable");
    }

    // New vitals received (heart rate + temperature)
    if (bleModule.hasNewVitals()) {
        bleModule.clearVitalsFlag();
        sendVitals();
    }

    // New battery data received
    if (bleModule.hasNewBattery()) {
        bleModule.clearBatteryFlag();
        sendBattery();
    }

    delay(100);     // Small delay to avoid busy-looping
}