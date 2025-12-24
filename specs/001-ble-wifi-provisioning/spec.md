# Feature Specification: BLE WiFi Provisioning & Time Sync

**Feature Branch**: `001-ble-wifi-provisioning`
**Created**: 2025-12-24
**Status**: Draft
**Input**: User description: "使用 ESP32-S3 内置的蓝牙模块实现配对和通信功能，再基于蓝牙传输的 WiFi 名称和密码实现WiFi连接。 联网之后更新设备时间。"

## User Scenarios & Testing

### User Story 1 - BLE GATT Server & Communication (Priority: P1)

As a developer/user, I want to connect to the ESP32-S3 via Bluetooth Low Energy (BLE) and inspect its services, so that I can verify the device is ready to receive data.

**Why this priority**: Fundamental transport layer required for subsequent features.

**Independent Test**: Use a generic BLE mobile app (e.g., nRF Connect, LightBlue) to scan and connect.
- **Given** the device is powered on
- **When** I scan for BLE devices on my phone
- **Then** I should see a device named "ESP32-S3-Learn" (or similar)
- **When** I connect to it
- **Then** I should see a custom GATT Service with characteristics for SSID and Password

---

### User Story 2 - WiFi Credentials Transfer & Connection (Priority: P2)

As a user, I want to send my WiFi SSID and Password to the device via BLE, so that the device can connect to the internet without hardcoded credentials.

**Why this priority**: Core functionality requested by the user.

**Independent Test**: Write data to BLE characteristics and observe serial logs.
- **Given** I am connected to the device via BLE
- **When** I write my WiFi SSID to the "SSID Characteristic"
- **And** I write my WiFi Password to the "Password Characteristic"
- **Then** the device serial logs should indicate reception of credentials
- **And** the device should attempt to connect to the WiFi network
- **And** the logs should show "WiFi Connected" and an IP address assignment

---

### User Story 3 - Time Synchronization (Priority: P3)

As a user, I want the device to automatically update its system time from the internet after connecting to WiFi, so that logs and events have accurate timestamps.

**Why this priority**: Enhances utility but depends on successful WiFi connection.

**Independent Test**: Observe serial logs after WiFi connection.
- **Given** the device has successfully connected to WiFi
- **When** I wait for a few seconds
- **Then** the serial logs should show "Time synchronized"
- **And** the device should print the current correct date and time (e.g., via `localtime`)

### Edge Cases

- **Wrong Credentials**: If connection fails due to wrong password, device should log the error and remain in BLE provisioning mode (or clear credentials to allow retry).
- **Network Unavailable**: If AP is not found, device should retry for a limited time (e.g., 3 attempts) then log timeout.
- **BLE Disconnect**: If user disconnects BLE before sending both SSID and Password, the partial data should be discarded.
- **Time Sync Fail**: If NTP server is unreachable, device should log a warning but continue operating (time will remain at epoch).

## Requirements

### Functional Requirements

- **FR-001**: Device MUST initialize a standard Bluetooth LE stack (compatible with ESP32-S3).
- **FR-002**: Device MUST advertise with a readable local name (e.g., "ESP-Provis").
- **FR-003**: Device MUST implement a GATT Server with at least one custom Service.
- **FR-004**: GATT Service MUST include a Writable Characteristic for **SSID**.
- **FR-005**: GATT Service MUST include a Writable Characteristic for **Password**.
- **FR-006**: Upon receiving both SSID and Password, the device MUST attempt to connect to the specified WiFi network.
- **FR-007**: Device MUST implement SNTP (Simple Network Time Protocol) client to fetch time from a public NTP server (e.g., pool.ntp.org or cn.pool.ntp.org).
- **FR-008**: Device MUST update its internal RTC (Real Time Clock) upon successful SNTP response.
- **FR-009**: Device MUST print the formatted local time to the serial console after synchronization.

### Key Entities

- **BLE Service**: A container for the provisioning characteristics (UUID required).
- **WiFi Credentials**: Pair of strings (SSID, Password) stored temporarily for connection.
- **System Time**: The internal `struct tm` or time_t value managed by the ESP32 RTC.

## Success Criteria

### Measurable Outcomes

- **SC-001**: Device is discoverable by BLE scanners within 5 seconds of boot.
- **SC-002**: WiFi connection process is initiated within 2 seconds of receiving credentials via BLE.
- **SC-003**: System time is accurate to within ±5 seconds of actual time after synchronization.
- **SC-004**: Process (BLE Connect -> Provision -> WiFi Connect -> Time Sync) completes successfully in under 30 seconds (assuming stable network).

## Assumptions

- User has a smartphone with a generic BLE debugging app (nRF Connect, etc.).
- The WiFi network is 2.4GHz (ESP32-S3 limitation) and uses WPA2 Personal security.
- Standard ESP-IDF SNTP component is sufficient.
- Data retention across reboots is NOT required for this iteration (credentials can be lost on reset).
