// Header Files
#include "WifiModule.h"
#include <WiFi.h>
#include <HTTPClient.h>

// Constructor - stores wifi credentials
WifiModule::WifiModule(const char* ssid, const char* password)
    : _ssid(ssid), _password(password) {}

// Shared connection logic used by both begin() and reconnect()
bool WifiModule::connectWifi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(_ssid, _password);

    // Try to connect to Wifi (20 tries ~ 10s max)
    int retries = 0;
    while (WiFi.status() != WL_CONNECTED && retries < 20) {
        delay(500);
        Serial.print(".");
        retries++;
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("Wi-Fi connected - IP: ");
        Serial.println(WiFi.localIP());
        return true;
    }

    Serial.println("Wi-Fi connection failed");
    return false;
}

// Connect to WiFi on startup
void WifiModule::begin() {
    Serial.print("Connecting to Wi-Fi");
    connectWifi();
}

// Helper function - tells us if board is connected to wifi
bool WifiModule::isConnected() {
    return WiFi.status() == WL_CONNECTED;
}

// Tries to reconnect if needed
bool WifiModule::reconnect() {
    if (isConnected()) return true;

    Serial.print("Reconnecting to Wi-Fi");
    WiFi.disconnect();
    return connectWifi();
}

// POST JSON to a given URL over plain HTTP
bool WifiModule::sendJson(const char* url, const char* jsonPayload) {

    // Check if connected to Wifi
    if (!isConnected()) {
        if (!reconnect()) return false;
    }

    // Plain HTTP - no SSL needed
    HTTPClient http;
    http.begin(url);
    http.addHeader("Content-Type", "application/json");

    // POST data to backend
    int httpCode = http.POST(jsonPayload);

    // Debugging - checks if data was sent successfully
    bool success = (httpCode >= 200 && httpCode < 300);

    if (success) {
        Serial.printf("HTTP %d - Data sent\n", httpCode);
    } else {
        Serial.printf("HTTP %d - Failed\n", httpCode);
    }

    http.end();
    return success;
}