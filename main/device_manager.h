#pragma once

#include <string>
#include <mutex>

enum class WifiState {
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
    FAIL
};

enum class BleState {
    IDLE,
    ADVERTISING,
    CONNECTED
};

class DeviceManager {
public:
    static DeviceManager& getInstance() {
        static DeviceManager instance;
        return instance;
    }

    // Delete copy constructor and assignment operator
    DeviceManager(const DeviceManager&) = delete;
    DeviceManager& operator=(const DeviceManager&) = delete;

    void setWifiState(WifiState state);
    WifiState getWifiState() const;

    void setBleState(BleState state);
    BleState getBleState() const;

    void setIpAddress(const std::string& ip);
    std::string getIpAddress() const;

    void setBleClientAddr(const std::string& addr);
    std::string getBleClientAddr() const;

    void setSystemTime(time_t time);
    time_t getSystemTime() const;

    void setWebServerOn(bool on);
    bool isWebServerOn() const;

private:
    DeviceManager() = default;

    mutable std::mutex mutex_;
    WifiState wifiState_ = WifiState::DISCONNECTED;
    BleState bleState_ = BleState::IDLE;
    std::string ipAddress_;
    std::string bleClientAddr_;
    time_t systemTime_ = 0;
    bool webServerOn_ = false;
};

