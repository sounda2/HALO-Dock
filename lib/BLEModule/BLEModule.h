#ifndef BLE_MODULE_H
#define BLE_MODULE_H

#include <Arduino.h>
#include <NimBLEDevice.h>

// HALO GATT UUIDs (must match peripheral / nRF52810)
#define HALO_SERVICE_UUID           "4880a6b5-f3e2-4e09-8654-8a4e27b55c01"
#define HEART_RATE_CHAR_UUID        "4880a6b5-f3e2-4e09-8654-8a4e27b55c02"
#define TEMPERATURE_CHAR_UUID       "4880a6b5-f3e2-4e09-8654-8a4e27b55c03"
#define BATTERY_LEVEL_CHAR_UUID     "4880a6b5-f3e2-4e09-8654-8a4e27b55c04"
#define CHARGING_STATUS_CHAR_UUID   "4880a6b5-f3e2-4e09-8654-8a4e27b55c05"

class BLEModule {
public:
    BLEModule(const char* targetDeviceName);

    void begin();
    bool scanAndConnect(uint32_t scanTimeSeconds = 5);
    bool isConnected();

    // Latest received data
    uint8_t getHeartRate();
    int16_t getTemperature();
    uint8_t getBatteryLevel();
    uint8_t getChargingStatus();

    // New data flags
    bool hasNewVitals();
    void clearVitalsFlag();

    bool hasNewBattery();
    void clearBatteryFlag();

private:
    const char* _targetDeviceName;
    NimBLEClient* _pClient;
    NimBLEAdvertisedDevice* _pTargetDevice;

    // Latest values
    volatile uint8_t _heartRate;
    volatile int16_t _temperature;
    volatile uint8_t _batteryLevel;
    volatile uint8_t _chargingStatus;

    // Flags
    volatile bool _newVitals;
    volatile bool _newBattery;
    volatile bool _connected;

    // Internal helpers
    bool connectToDevice();
    bool subscribeToCharacteristics();

    // Static callbacks
    static BLEModule* _instance;
    static void onHeartRateNotify(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify);
    static void onTemperatureNotify(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify);
    static void onBatteryNotify(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify);
    static void onChargingNotify(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify);

    // Connection callback
    class ClientCallbacks : public NimBLEClientCallbacks {
    public:
        ClientCallbacks(BLEModule* parent);
        void onConnect(NimBLEClient* pClient) override;
        void onDisconnect(NimBLEClient* pClient) override;
    private:
        BLEModule* _parent;
    };
};

#endif