#include "web_server.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "cJSON.h"
#include "device_manager.h"
#include "audio_manager.h"

static const char* TAG = "WebServer";
static httpd_handle_t server = NULL;

static esp_err_t record_post_handler(httpd_req_t *req) {
    char buf[100];
    int ret, remaining = req->content_len;
    if (remaining >= sizeof(buf)) remaining = sizeof(buf) - 1;
    
    ret = httpd_req_recv(req, buf, remaining);
    if (ret <= 0) return ESP_FAIL;
    buf[ret] = 0;
    
    cJSON *root = cJSON_Parse(buf);
    if (!root) return ESP_FAIL;
    
    cJSON *action = cJSON_GetObjectItem(root, "action");
    esp_err_t res = ESP_FAIL;
    if (cJSON_IsString(action)) {
        if (strcmp(action->valuestring, "start") == 0) {
            res = AudioManager::getInstance().startRecording();
        } else if (strcmp(action->valuestring, "stop") == 0) {
            res = AudioManager::getInstance().stopRecording();
        } else if (strcmp(action->valuestring, "loopback_start") == 0) {
            res = AudioManager::getInstance().startLoopback();
        } else if (strcmp(action->valuestring, "loopback_stop") == 0) {
            res = AudioManager::getInstance().stopLoopback();
        }
    }
    cJSON_Delete(root);
    
    if (res == ESP_OK) httpd_resp_send(req, "OK", 2);
    else httpd_resp_send_500(req);
    return ESP_OK;
}

static esp_err_t download_wav_handler(httpd_req_t *req) {
    const uint8_t* data = AudioManager::getInstance().getRecordedData();
    size_t len = AudioManager::getInstance().getRecordedDataSize();
    
    if (!data || len == 0) {
        httpd_resp_send_404(req);
        return ESP_OK;
    }
    
    httpd_resp_set_type(req, "audio/wav");
    
    size_t sent = 0;
    size_t chunk_size = 4096;
    while (sent < len) {
        size_t to_send = len - sent;
        if (to_send > chunk_size) to_send = chunk_size;
        if (httpd_resp_send_chunk(req, (const char*)data + sent, to_send) != ESP_OK) {
            return ESP_FAIL;
        }
        sent += to_send;
    }
    httpd_resp_send_chunk(req, NULL, 0);
    return ESP_OK;
}

static esp_err_t upload_mp3_handler(httpd_req_t *req) {
    size_t total_len = req->content_len;
    if (total_len > AudioManager::getInstance().getMp3BufferSize()) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "File too large");
        return ESP_FAIL;
    }
    
    uint8_t* buffer = AudioManager::getInstance().getMp3Buffer();
    if (!buffer) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    int received = 0;
    int remaining = total_len;
    
    while (remaining > 0) {
        int ret = httpd_req_recv(req, (char*)(buffer + received), remaining);
        if (ret <= 0) {
            if (ret == HTTPD_SOCK_ERR_TIMEOUT) continue;
            return ESP_FAIL;
        }
        received += ret;
        remaining -= ret;
    }
    
    AudioManager::getInstance().setMp3DataSize(received);
    httpd_resp_send(req, "Uploaded", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

static esp_err_t play_post_handler(httpd_req_t *req) {
    char buf[100];
    int ret, remaining = req->content_len;
    if (remaining >= sizeof(buf)) remaining = sizeof(buf) - 1;
    
    ret = httpd_req_recv(req, buf, remaining);
    if (ret <= 0) return ESP_FAIL;
    buf[ret] = 0;
    
    cJSON *root = cJSON_Parse(buf);
    if (!root) return ESP_FAIL;
    
    cJSON *action = cJSON_GetObjectItem(root, "action");
    esp_err_t res = ESP_FAIL;
    if (cJSON_IsString(action)) {
        if (strcmp(action->valuestring, "wav") == 0) {
            res = AudioManager::getInstance().playWav(NULL, 0);
        } else if (strcmp(action->valuestring, "mp3") == 0) {
            res = AudioManager::getInstance().playMp3(NULL, 0);
        } else if (strcmp(action->valuestring, "stop") == 0) {
            res = AudioManager::getInstance().stopPlayback();
        }
    }
    cJSON_Delete(root);
    
    if (res == ESP_OK) httpd_resp_send(req, "OK", 2);
    else httpd_resp_send_500(req);
    return ESP_OK;
}

static esp_err_t volume_post_handler(httpd_req_t *req) {
    char buf[100];
    int ret, remaining = req->content_len;
    if (remaining >= sizeof(buf)) remaining = sizeof(buf) - 1;
    
    ret = httpd_req_recv(req, buf, remaining);
    if (ret <= 0) return ESP_FAIL;
    buf[ret] = 0;
    
    cJSON *root = cJSON_Parse(buf);
    if (!root) return ESP_FAIL;
    
    cJSON *level = cJSON_GetObjectItem(root, "level");
    if (cJSON_IsNumber(level)) {
        AudioManager::getInstance().setVolume((uint8_t)level->valueint);
        httpd_resp_send(req, "OK", 2);
    } else {
        httpd_resp_send_500(req);
    }
    cJSON_Delete(root);
    return ESP_OK;
}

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

static const httpd_uri_t api_record = {
    .uri       = "/api/record",
    .method    = HTTP_POST,
    .handler   = record_post_handler,
    .user_ctx  = NULL
};

static const httpd_uri_t api_download = {
    .uri       = "/api/download/wav",
    .method    = HTTP_GET,
    .handler   = download_wav_handler,
    .user_ctx  = NULL
};

static const httpd_uri_t api_upload = {
    .uri       = "/api/upload/mp3",
    .method    = HTTP_POST,
    .handler   = upload_mp3_handler,
    .user_ctx  = NULL
};

static const httpd_uri_t api_play = {
    .uri       = "/api/play",
    .method    = HTTP_POST,
    .handler   = play_post_handler,
    .user_ctx  = NULL
};

static const httpd_uri_t api_volume = {
    .uri       = "/api/volume",
    .method    = HTTP_POST,
    .handler   = volume_post_handler,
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
        httpd_register_uri_handler(server, &api_record);
        httpd_register_uri_handler(server, &api_download);
        httpd_register_uri_handler(server, &api_upload);
        httpd_register_uri_handler(server, &api_play);
        httpd_register_uri_handler(server, &api_volume);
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
