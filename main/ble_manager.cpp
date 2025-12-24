#include "ble_manager.h"
#include "esp_log.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "device_manager.h"

static const char* TAG = "BleManager";
static const char* DEVICE_NAME = "ESP-Provis";

// UUIDs
// Service UUID: 00000001-1212-efde-1523-785feabcd123
static const ble_uuid128_t gatt_svc_uuid =
    BLE_UUID128_INIT(0x23, 0xd1, 0xbc, 0xea, 0x5f, 0x78, 0x23, 0x15, 0xde, 0xef, 0x12, 0x12, 0x01, 0x00, 0x00, 0x00);

// SSID Characteristic UUID: 00000002-...
static const ble_uuid128_t ssid_chr_uuid =
    BLE_UUID128_INIT(0x23, 0xd1, 0xbc, 0xea, 0x5f, 0x78, 0x23, 0x15, 0xde, 0xef, 0x12, 0x12, 0x02, 0x00, 0x00, 0x00);

// Password Characteristic UUID: 00000003-...
static const ble_uuid128_t pass_chr_uuid =
    BLE_UUID128_INIT(0x23, 0xd1, 0xbc, 0xea, 0x5f, 0x78, 0x23, 0x15, 0xde, 0xef, 0x12, 0x12, 0x03, 0x00, 0x00, 0x00);

// Control Characteristic UUID: 00000004-...
static const ble_uuid128_t ctrl_chr_uuid =
    BLE_UUID128_INIT(0x23, 0xd1, 0xbc, 0xea, 0x5f, 0x78, 0x23, 0x15, 0xde, 0xef, 0x12, 0x12, 0x04, 0x00, 0x00, 0x00);

// Status Characteristic UUID: 00000005-...
static const ble_uuid128_t status_chr_uuid =
    BLE_UUID128_INIT(0x23, 0xd1, 0xbc, 0xea, 0x5f, 0x78, 0x23, 0x15, 0xde, 0xef, 0x12, 0x12, 0x05, 0x00, 0x00, 0x00);

static uint8_t own_addr_type;

void ble_host_task(void* param) {
    ESP_LOGI(TAG, "BLE Host Task Started");
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static int ble_gap_event(struct ble_gap_event *event, void *arg);

static int ssid_chr_access(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt *ctxt, void *arg);
static int pass_chr_access(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt *ctxt, void *arg);
static int ctrl_chr_access(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt *ctxt, void *arg);
static int status_chr_access(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt *ctxt, void *arg);

static const struct ble_gatt_svc_def gatt_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &gatt_svc_uuid.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = &ssid_chr_uuid.u,
                .access_cb = ssid_chr_access,
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = &pass_chr_uuid.u,
                .access_cb = pass_chr_access,
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = &ctrl_chr_uuid.u,
                .access_cb = ctrl_chr_access,
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = &status_chr_uuid.u,
                .access_cb = status_chr_access,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
            },
            {
                0, /* No more characteristics */
            },
        }
    },
    {
        0, /* No more services */
    },
};

#include "wifi_manager.h"

static std::string temp_ssid;
static std::string temp_pass;

static int ssid_chr_access(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        char buf[33];
        int len = ctxt->om->om_len;
        if (len > 32) len = 32;
        memcpy(buf, ctxt->om->om_data, len);
        buf[len] = '\0';
        temp_ssid = std::string(buf);
        ESP_LOGI(TAG, "Received SSID: %s", temp_ssid.c_str());
        return 0;
    }
    return BLE_ATT_ERR_UNLIKELY;
}

static int pass_chr_access(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        char buf[65];
        int len = ctxt->om->om_len;
        if (len > 64) len = 64;
        memcpy(buf, ctxt->om->om_data, len);
        buf[len] = '\0';
        temp_pass = std::string(buf);
        ESP_LOGI(TAG, "Received Password: %s", temp_pass.c_str());

        // Trigger Connection if SSID is set
        if (!temp_ssid.empty()) {
            WifiManager::getInstance().connect(temp_ssid, temp_pass);
        }
        return 0;
    }
    return BLE_ATT_ERR_UNLIKELY;
}

#include "esp_sntp.h"

// ... imports

static int ctrl_chr_access(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        // Simple command parser (assume JSON-like string, looking for keywords for now for simplicity)
        // Real implementation should use cJSON
        std::string cmd((char*)ctxt->om->om_data, ctxt->om->om_len);
        ESP_LOGI(TAG, "Received Command: %s", cmd.c_str());

#include "web_server.h"

// ... imports

        if (cmd.find("sync_time") != std::string::npos) {
            ESP_LOGI(TAG, "Command: Sync Time");
            sntp_restart();
        } else if (cmd.find("reboot") != std::string::npos) {
            ESP_LOGI(TAG, "Command: Reboot");
            esp_restart();
        } else if (cmd.find("web_server_toggle") != std::string::npos) {
            if (DeviceManager::getInstance().isWebServerOn()) {
                WebServer::getInstance().stop();
            } else {
                WebServer::getInstance().start();
            }
        }
        return 0;
    }
    return BLE_ATT_ERR_UNLIKELY;
}

#include "cJSON.h"

// ... imports

static int status_chr_access(uint16_t conn_handle, uint16_t attr_handle, struct ble_gatt_access_ctxt *ctxt, void *arg) {
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        cJSON *root = cJSON_CreateObject();
        
        cJSON_AddNumberToObject(root, "wifi", (int)DeviceManager::getInstance().getWifiState());
        cJSON_AddStringToObject(root, "ip", DeviceManager::getInstance().getIpAddress().c_str());
        cJSON_AddNumberToObject(root, "time", (double)DeviceManager::getInstance().getSystemTime());

        char *json_str = cJSON_PrintUnformatted(root);
        int rc = os_mbuf_append(ctxt->om, json_str, strlen(json_str));
        
        free(json_str);
        cJSON_Delete(root);
        return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    return BLE_ATT_ERR_UNLIKELY;
}

static void on_reset(int reason) {
    ESP_LOGI(TAG, "Resetting state; reason=%d", reason);
}

static void on_sync(void) {
    ESP_LOGI(TAG, "Synced");
    BleManager::getInstance().startAdvertising();
}

esp_err_t BleManager::init() {
    ESP_LOGI(TAG, "Initializing NimBLE Stack");

    esp_err_t ret = nimble_port_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init nimble port");
        return ret;
    }

    ble_hs_cfg.reset_cb = on_reset;
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.gatts_register_cb = [](struct ble_gatt_register_ctxt *ctxt, void *arg) {
        if (ctxt->op == BLE_GATT_REGISTER_OP_SVC) {
            ESP_LOGD(TAG, "Registered Service %s", ble_uuid_to_str(ctxt->svc.svc_def->uuid, (char[64]){0}));
        } else if (ctxt->op == BLE_GATT_REGISTER_OP_CHR) {
            ESP_LOGD(TAG, "Registered Char %s", ble_uuid_to_str(ctxt->chr.chr_def->uuid, (char[64]){0}));
        }
    };
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;

    ble_svc_gap_init();
    ble_svc_gatt_init();

    ret = ble_gatts_count_cfg(gatt_svcs);
    if (ret != 0) {
        return ESP_FAIL;
    }

    ret = ble_gatts_add_svcs(gatt_svcs);
    if (ret != 0) {
        return ESP_FAIL;
    }

    nimble_port_freertos_init(ble_host_task);

    return ESP_OK;
}

esp_err_t BleManager::startAdvertising() {
    struct ble_gap_adv_params adv_params;
    struct ble_hs_adv_fields fields;
    int rc;

    memset(&fields, 0, sizeof fields);
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.name = (uint8_t *)DEVICE_NAME;
    fields.name_len = strlen(DEVICE_NAME);
    fields.name_is_complete = 1;

    rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "Error setting adv fields");
        return ESP_FAIL;
    }

    memset(&adv_params, 0, sizeof adv_params);
    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;
    
    rc = ble_gap_adv_start(own_addr_type, NULL, BLE_HS_FOREVER, &adv_params, ble_gap_event, NULL);
    if (rc != 0) {
        ESP_LOGE(TAG, "Error enabling advertising; rc=%d", rc);
        return ESP_FAIL;
    }

    DeviceManager::getInstance().setBleState(BleState::ADVERTISING);
    ESP_LOGI(TAG, "Advertising started");

    return ESP_OK;
}

static int ble_gap_event(struct ble_gap_event *event, void *arg) {
    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        ESP_LOGI(TAG, "connection %s; status=%d",
                 event->connect.status == 0 ? "established" : "failed",
                 event->connect.status);
        if (event->connect.status == 0) {
             DeviceManager::getInstance().setBleState(BleState::CONNECTED);
        } else {
             BleManager::getInstance().startAdvertising();
        }
        break;

    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGI(TAG, "disconnect; reason=%d", event->disconnect.reason);
        DeviceManager::getInstance().setBleState(BleState::IDLE);
        BleManager::getInstance().startAdvertising();
        break;
    }
    return 0;
}
