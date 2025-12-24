#include "device_manager.h"

void DeviceManager::setWifiState(WifiState state) {
    std::lock_guard<std::mutex> lock(mutex_);
    wifiState_ = state;
}

WifiState DeviceManager::getWifiState() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return wifiState_;
}

void DeviceManager::setBleState(BleState state) {
    std::lock_guard<std::mutex> lock(mutex_);
    bleState_ = state;
}

BleState DeviceManager::getBleState() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return bleState_;
}

void DeviceManager::setIpAddress(const std::string& ip) {
    std::lock_guard<std::mutex> lock(mutex_);
    ipAddress_ = ip;
}

std::string DeviceManager::getIpAddress() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return ipAddress_;
}

void DeviceManager::setBleClientAddr(const std::string& addr) {
    std::lock_guard<std::mutex> lock(mutex_);
    bleClientAddr_ = addr;
}

std::string DeviceManager::getBleClientAddr() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return bleClientAddr_;
}

void DeviceManager::setSystemTime(time_t time) {
    std::lock_guard<std::mutex> lock(mutex_);
    systemTime_ = time;
}

time_t DeviceManager::getSystemTime() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return systemTime_;
}

void DeviceManager::setWebServerOn(bool on) {
    std::lock_guard<std::mutex> lock(mutex_);
    webServerOn_ = on;
}

bool DeviceManager::isWebServerOn() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return webServerOn_;
}

