---
description: "Task list for BLE WiFi Provisioning feature"
---

# Tasks: BLE WiFi Provisioning & Time Sync

**Input**: Design documents from `/specs/001-ble-wifi-provisioning/`
**Prerequisites**: plan.md, spec.md, data-model.md, contracts/, research.md

**Organization**: Tasks are grouped by user story to enable independent implementation and testing of each story.

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Project initialization and basic structure

- [ ] T001 Initialize ESP-IDF project structure in `main/` (CMakeLists, Kconfig)
- [ ] T002 Configure project for C++17 and ESP32-S3 in `sdkconfig` defaults
- [ ] T003 [P] Configure partition table for NVS and factory app
- [ ] T004 [P] Create `main/main.cpp` with app_main entry point

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Core infrastructure that MUST be complete before ANY user story can be implemented

- [ ] T005 Initialize NVS Flash storage in `main/main.cpp`
- [ ] T006 Initialize ESP-IDF Logging framework (ESP_LOGx tags)
- [ ] T007 Create `WifiManager` class skeleton in `main/wifi_manager.h` and `main/wifi_manager.cpp`
- [ ] T008 Create `BleManager` class skeleton in `main/ble_manager.h` and `main/ble_manager.cpp`
- [ ] T009 Create `WebServer` class skeleton in `main/web_server.h` and `main/web_server.cpp`
- [ ] T010 Implement `DeviceManager` singleton for shared state (WifiState, BleState) in `main/device_manager.h`

**Checkpoint**: Foundation ready - class structures defined, NVS/Log initialized.

---

## Phase 3: User Story 1 - BLE GATT Server & Communication (Priority: P1)

**Goal**: Connect to ESP32-S3 via BLE and inspect services.

**Independent Test**: Connect with nRF Connect App, verify "ESP-Provis" name and Services.

### Implementation for User Story 1

- [ ] T011 [US1] Initialize NimBLE stack (Host & Controller) in `BleManager::init()`
- [ ] T012 [US1] Implement BLE GAP Advertising (Name: "ESP-Provis") in `BleManager::startAdvertising()`
- [ ] T013 [US1] Define GATT Service and Characteristics (SSID, Pass, Control, Status) in `BleManager`
- [ ] T014 [US1] Implement GATT Server callbacks for Read/Write events
- [ ] T015 [US1] Integrate `BleManager` into `app_main` to start on boot

**Checkpoint**: Device is discoverable and connectable via BLE.

---

## Phase 4: User Story 2 - WiFi Credentials Transfer & Connection (Priority: P2)

**Goal**: Send credentials via BLE and connect to WiFi.

**Independent Test**: Write SSID/Pass via BLE, observe "WiFi Connected" log and IP address.

### Implementation for User Story 2

- [ ] T016 [US2] Implement `WifiManager::connect(ssid, pass)` using `esp_wifi` APIs
- [ ] T017 [US2] Implement NVS storage for credentials in `WifiManager::saveCredentials()`
- [ ] T018 [US2] Wire BLE "SSID" and "Password" write callbacks to trigger `WifiManager::connect`
- [ ] T019 [US2] Implement `WifiManager` event loop handlers (CONNECTED, DISCONNECTED, GOT_IP)
- [ ] T020 [US2] Update `DeviceManager` state upon WiFi events (IP, State)
- [ ] T021 [US2] Implement auto-connect on boot in `WifiManager::init()` reading from NVS

**Checkpoint**: Device can connect to WiFi via BLE provisioning and auto-connects on reboot.

---

## Phase 5: User Story 3 - Time Synchronization (Priority: P3)

**Goal**: Auto-update system time from NTP after WiFi connection.

**Independent Test**: Logs show "Time synced" and correct local time after WiFi connect.

### Implementation for User Story 3

- [ ] T022 [US3] Initialize SNTP client in `WifiManager` (or separate `TimeManager`)
- [ ] T023 [US3] Configure SNTP callback to log time upon sync
- [ ] T024 [US3] Trigger SNTP init/sync in `WifiManager` "GOT_IP" event handler
- [ ] T025 [US3] Implement "Time" field update in `DeviceManager` state
- [ ] T026 [US3] Implement BLE Control Command "sync_time" handling

**Checkpoint**: System time is accurate after WiFi connection.

---

## Phase 6: Web Dashboard & Status (Bonus/Implied)

**Goal**: View status via Web Browser and BLE Status Characteristic.

### Implementation for Web/Status

- [ ] T027 Initialize `esp_http_server` in `WebServer::init()`
- [ ] T028 Implement GET `/api/status` handler returning JSON from `DeviceManager`
- [ ] T029 Implement GET `/` handler serving embedded HTML dashboard
- [ ] T030 Wire BLE "Status" Characteristic to return JSON from `DeviceManager`
- [ ] T031 Wire BLE Control Command "web_server_toggle" to Start/Stop `WebServer`

---

## Phase 7: Polish & Cross-Cutting Concerns

**Purpose**: Improvements that affect multiple user stories

- [ ] T032 Refine BLE Security (Bonding/Pairing) settings
- [ ] T033 Implement graceful shutdown/reboot command handling
- [ ] T034 Add error handling for bad credentials / timeouts
- [ ] T035 [P] Update `README.md` with usage instructions

## Dependencies & Execution Order

1. **Setup & Foundational** (T001-T010) must complete first.
2. **User Story 1** (T011-T015) blocks Story 2 (needs BLE to send creds).
3. **User Story 2** (T016-T021) blocks Story 3 (needs WiFi for NTP).
4. **User Story 3** (T022-T026) depends on Story 2.
5. **Web/Status** (T027-T031) can be done in parallel with Story 3 after Story 2 is done.

## Implementation Strategy

1. **MVP**: Complete Phases 1, 2, 3, 4 (BLE Provisioning -> WiFi Connect).
2. **Enhanced**: Add Phase 5 (Time Sync).
3. **Full**: Add Phase 6 (Web Dashboard).

