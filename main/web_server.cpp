#include "web_server.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "cJSON.h"
#include "device_manager.h"

static const char* TAG = "WebServer";
static httpd_handle_t server = NULL;

static esp_err_t root_get_handler(httpd_req_t *req) {
    const char* resp_str = 
        "<!DOCTYPE html><html><body>"
        "<h1>ESP32-S3 Status</h1>"
        "<div id='status'>Loading...</div>"
        "<script>"
        "fetch('/api/status').then(r=>r.json()).then(d=>{"
        "document.getElementById('status').innerHTML = '<pre>' + JSON.stringify(d, null, 2) + '</pre>';"
        "});"
        "</script>"
        "</body></html>";
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

static esp_err_t status_get_handler(httpd_req_t *req) {
    cJSON *root = cJSON_CreateObject();
    
    // WiFi
    cJSON *wifi = cJSON_CreateObject();
    cJSON_AddNumberToObject(wifi, "state", (int)DeviceManager::getInstance().getWifiState());
    cJSON_AddStringToObject(wifi, "ip", DeviceManager::getInstance().getIpAddress().c_str());
    cJSON_AddItemToObject(root, "wifi", wifi);

    // BLE
    cJSON *ble = cJSON_CreateObject();
    cJSON_AddNumberToObject(ble, "state", (int)DeviceManager::getInstance().getBleState());
    cJSON_AddStringToObject(ble, "client", DeviceManager::getInstance().getBleClientAddr().c_str());
    cJSON_AddItemToObject(root, "ble", ble);

    // System
    cJSON *sys = cJSON_CreateObject();
    cJSON_AddNumberToObject(sys, "time", (double)DeviceManager::getInstance().getSystemTime());
    cJSON_AddNumberToObject(sys, "heap", esp_get_free_heap_size());
    cJSON_AddItemToObject(root, "system", sys);

    const char *json_str = cJSON_PrintUnformatted(root);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json_str, strlen(json_str));
    
    free((void*)json_str);
    cJSON_Delete(root);
    return ESP_OK;
}

static const httpd_uri_t root = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = root_get_handler,
    .user_ctx  = NULL
};

static const httpd_uri_t status_api = {
    .uri       = "/api/status",
    .method    = HTTP_GET,
    .handler   = status_get_handler,
    .user_ctx  = NULL
};

esp_err_t WebServer::init() {
    ESP_LOGI(TAG, "Initializing Web Server...");
    return ESP_OK;
}

esp_err_t WebServer::start() {
    if (server) return ESP_OK;

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;

    ESP_LOGI(TAG, "Starting server on port: '%d'", config.server_port);
    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_register_uri_handler(server, &root);
        httpd_register_uri_handler(server, &status_api);
        DeviceManager::getInstance().setWebServerOn(true);
        return ESP_OK;
    }
    return ESP_FAIL;
}

esp_err_t WebServer::stop() {
    if (server) {
        httpd_stop(server);
        server = NULL;
        DeviceManager::getInstance().setWebServerOn(false);
    }
    return ESP_OK;
}
