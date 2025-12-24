#pragma once

#include "esp_err.h"

class WebServer {
public:
    static WebServer& getInstance() {
        static WebServer instance;
        return instance;
    }

    esp_err_t init();
    esp_err_t start();
    esp_err_t stop();

private:
    WebServer() = default;
};

