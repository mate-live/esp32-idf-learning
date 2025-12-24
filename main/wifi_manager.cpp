#include "wifi_manager.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "device_manager.h"
#include "string.h"

static const char* TAG = "WifiManager";
static const char* NVS_NAMESPACE = "storage";
static const char* NVS_KEY_SSID = "ssid";
static const char* NVS_KEY_PASS = "password";

esp_err_t WifiManager::init() {
    ESP_LOGI(TAG, "Initializing WiFi Manager...");

    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &WifiManager::eventHandler,
                                                        NULL,
                                                        NULL));
#include "esp_sntp.h"
#include "time.h"

// ... imports

static void time_sync_notification_cb(struct timeval *tv) {
    ESP_LOGI(TAG, "Notification of a time synchronization event");
    time_t now;
    struct tm timeinfo;
    time(&now);
    localtime_r(&now, &timeinfo);
    
    // Log time
    char strftime_buf[64];
    strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
    ESP_LOGI(TAG, "The current date/time is: %s", strftime_buf);

    DeviceManager::getInstance().setSystemTime(now);
}

// ... init ...

    // SNTP Init
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "pool.ntp.org");
    sntp_set_time_sync_notification_cb(time_sync_notification_cb);
    sntp_init();

    wifi_config_t wifi_config = {};
    size_t ssid_len = sizeof(wifi_config.sta.ssid);
    size_t pass_len = sizeof(wifi_config.sta.password);

    nvs_handle_t my_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &my_handle);
    if (err == ESP_OK) {
        if (nvs_get_str(my_handle, NVS_KEY_SSID, (char*)wifi_config.sta.ssid, &ssid_len) == ESP_OK &&
            nvs_get_str(my_handle, NVS_KEY_PASS, (char*)wifi_config.sta.password, &pass_len) == ESP_OK) {
            
            ESP_LOGI(TAG, "Found stored credentials for SSID: %s", wifi_config.sta.ssid);
            
            ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
            ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
            ESP_ERROR_CHECK(esp_wifi_start());
        }
        nvs_close(my_handle);
    } else {
        ESP_LOGI(TAG, "No stored credentials found");
        // Initialize WiFi but don't start connection until credentials provided
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
        ESP_ERROR_CHECK(esp_wifi_start());
    }

    return ESP_OK;
}

esp_err_t WifiManager::connect(const std::string& ssid, const std::string& password) {
    ESP_LOGI(TAG, "Connecting to WiFi SSID: %s", ssid.c_str());

    wifi_config_t wifi_config = {};
    strncpy((char*)wifi_config.sta.ssid, ssid.c_str(), sizeof(wifi_config.sta.ssid));
    strncpy((char*)wifi_config.sta.password, password.c_str(), sizeof(wifi_config.sta.password));
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    
    // Save credentials
    saveCredentials(ssid, password);

    ESP_ERROR_CHECK(esp_wifi_disconnect());
    ESP_ERROR_CHECK(esp_wifi_connect());

    DeviceManager::getInstance().setWifiState(WifiState::CONNECTING);

    return ESP_OK;
}

esp_err_t WifiManager::saveCredentials(const std::string& ssid, const std::string& password) {
    ESP_LOGI(TAG, "Saving Credentials...");
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &my_handle);
    if (err == ESP_OK) {
        nvs_set_str(my_handle, NVS_KEY_SSID, ssid.c_str());
        nvs_set_str(my_handle, NVS_KEY_PASS, password.c_str());
        nvs_commit(my_handle);
        nvs_close(my_handle);
        return ESP_OK;
    }
    return err;
}

void WifiManager::eventHandler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        // Only connect if we have config
        wifi_config_t conf;
        if (esp_wifi_get_config(WIFI_IF_STA, &conf) == ESP_OK) {
            if (strlen((char*)conf.sta.ssid) > 0) {
                 esp_wifi_connect();
            }
        }
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "WiFi Disconnected");
        DeviceManager::getInstance().setWifiState(WifiState::DISCONNECTED);
        // Optional: retry logic
#include "web_server.h"

// ... 

    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
        
        char ipStr[16];
        sprintf(ipStr, IPSTR, IP2STR(&event->ip_info.ip));
        DeviceManager::getInstance().setIpAddress(ipStr);
        DeviceManager::getInstance().setWifiState(WifiState::CONNECTED);

        // Start Web Server
        WebServer::getInstance().start();
    }
}
