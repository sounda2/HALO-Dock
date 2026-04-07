#ifndef WIFI_MODULE_H
#define WIFI_MODULE_H

#include <Arduino.h>

class WifiModule {
public:
    WifiModule(const char* ssid, const char* password);

    void begin();
    bool isConnected();
    bool reconnect();
    bool sendJson(const char* url, const char* jsonPayload);

private:
    const char* _ssid;
    const char* _password;

    bool connectWifi();
};

#endif