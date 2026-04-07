#include "BLEModule.h"

// Static instance pointer for callbacks
BLEModule* BLEModule::_instance = nullptr;

// ---- Constructor ----
BLEModule::BLEModule(const char* targetDeviceName)
    : _targetDeviceName(targetDeviceName),
      _pClient(nullptr),
      _pTargetDevice(nullptr),
      _heartRate(0),
      _temperature(0),
      _batteryLevel(0),
      _chargingStatus(0),
      _newVitals(false),
      _newBattery(false),
      _connected(false) {
    _instance = this;
}

// ---- Public methods ----

void BLEModule::begin() {
    NimBLEDevice::init("");
    NimBLEDevice::setMTU(517);
}

bool BLEModule::scanAndConnect(uint32_t scanTimeSeconds) {
    _pTargetDevice = nullptr;

    NimBLEScan* pScan = NimBLEDevice::getScan();
    pScan->setActiveScan(true);
    pScan->setInterval(100);
    pScan->setWindow(99);

    Serial.println("Scanning for HALO device...");
    NimBLEScanResults results = pScan->start(scanTimeSeconds);

    // Search results for our device by name
    for (int i = 0; i < results.getCount(); i++) {
        NimBLEAdvertisedDevice device = results.getDevice(i);

        if (device.haveName() &&
            strcmp(device.getName().c_str(), _targetDeviceName) == 0) {

            Serial.printf("Found target: %s (%s)\n",
                           device.getName().c_str(),
                           device.getAddress().toString().c_str());

            _pTargetDevice = new NimBLEAdvertisedDevice(device);
            break;
        }
    }

    pScan->clearResults();

    if (_pTargetDevice == nullptr) {
        Serial.println("HALO device not found");
        return false;
    }

    Serial.println("HALO device found - connecting...");
    return connectToDevice();
}

bool BLEModule::isConnected()       { return _connected; }
uint8_t BLEModule::getHeartRate()   { return _heartRate; }
int16_t BLEModule::getTemperature() { return _temperature; }
uint8_t BLEModule::getBatteryLevel()    { return _batteryLevel; }
uint8_t BLEModule::getChargingStatus()  { return _chargingStatus; }

bool BLEModule::hasNewVitals()      { return _newVitals; }
void BLEModule::clearVitalsFlag()   { _newVitals = false; }
bool BLEModule::hasNewBattery()     { return _newBattery; }
void BLEModule::clearBatteryFlag()  { _newBattery = false; }

// ---- Internal: Connect and subscribe ----

bool BLEModule::connectToDevice() {
    _pClient = NimBLEDevice::createClient();
    _pClient->setClientCallbacks(new ClientCallbacks(this));

    if (!_pClient->connect(_pTargetDevice)) {
        Serial.println("Connection failed");
        return false;
    }

    Serial.printf("Connected - negotiated MTU: %d\n", _pClient->getMTU());

    if (!subscribeToCharacteristics()) {
        Serial.println("Failed to subscribe to characteristics");
        _pClient->disconnect();
        return false;
    }

    _connected = true;
    Serial.println("All characteristics subscribed - receiving data");
    return true;
}

bool BLEModule::subscribeToCharacteristics() {
    // Find the HALO service
    NimBLERemoteService* pService = _pClient->getService(HALO_SERVICE_UUID);
    if (pService == nullptr) {
        Serial.println("HALO service not found");
        return false;
    }
    Serial.println("HALO service discovered");

    // Helper lambda: find characteristic and subscribe to notifications
    auto subscribe = [&](const char* uuid,
                         void (*callback)(NimBLERemoteCharacteristic*, uint8_t*, size_t, bool),
                         const char* name) -> bool {

        NimBLERemoteCharacteristic* pChar = pService->getCharacteristic(uuid);
        if (pChar == nullptr) {
            Serial.printf("  %s characteristic not found\n", name);
            return false;
        }
        if (pChar->canNotify()) {
            if (pChar->subscribe(true, callback)) {
                Serial.printf("  %s - subscribed\n", name);
                return true;
            }
            Serial.printf("  %s - subscribe failed\n", name);
            return false;
        }
        Serial.printf("  %s - notify not supported\n", name);
        return false;
    };

    bool ok = true;
    ok &= subscribe(HEART_RATE_CHAR_UUID,       onHeartRateNotify,   "Heart rate");
    ok &= subscribe(TEMPERATURE_CHAR_UUID,       onTemperatureNotify, "Temperature");
    ok &= subscribe(BATTERY_LEVEL_CHAR_UUID,     onBatteryNotify,     "Battery");
    ok &= subscribe(CHARGING_STATUS_CHAR_UUID,   onChargingNotify,    "Charging");

    return ok;
}

// ---- Notification callbacks ----

void BLEModule::onHeartRateNotify(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify) {
    if (_instance && length >= 1) {
        _instance->_heartRate = pData[0];
        _instance->_newVitals = true;
    }
}

void BLEModule::onTemperatureNotify(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify) {
    if (_instance && length >= 2) {
        _instance->_temperature = *((int16_t*)pData);
        _instance->_newVitals = true;
    }
}

void BLEModule::onBatteryNotify(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify) {
    if (_instance && length >= 1) {
        _instance->_batteryLevel = pData[0];
        _instance->_newBattery = true;
    }
}

void BLEModule::onChargingNotify(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify) {
    if (_instance && length >= 1) {
        _instance->_chargingStatus = pData[0];
        _instance->_newBattery = true;
    }
}

// ---- Connection callbacks ----

BLEModule::ClientCallbacks::ClientCallbacks(BLEModule* parent) : _parent(parent) {}

void BLEModule::ClientCallbacks::onConnect(NimBLEClient* pClient) {
    Serial.println("BLE connected");
}

void BLEModule::ClientCallbacks::onDisconnect(NimBLEClient* pClient) {
    _parent->_connected = false;
    Serial.println("BLE disconnected");
}