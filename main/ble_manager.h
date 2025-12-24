#pragma once

#include "esp_err.h"

class BleManager {
public:
    static BleManager& getInstance() {
        static BleManager instance;
        return instance;
    }

    esp_err_t init();
    esp_err_t startAdvertising();

private:
    BleManager() = default;
};

