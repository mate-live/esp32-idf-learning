#pragma once

#include <string>
#include "esp_err.h"

class WifiManager {
public:
    static WifiManager& getInstance() {
        static WifiManager instance;
        return instance;
    }

    esp_err_t init();
    esp_err_t connect(const std::string& ssid, const std::string& password);
    esp_err_t saveCredentials(const std::string& ssid, const std::string& password);
    
private:
    WifiManager() = default;
    
    // Internal event handlers
    static void eventHandler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
};

