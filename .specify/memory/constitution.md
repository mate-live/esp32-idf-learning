<!--
Sync Impact Report:
- Version: Template -> 1.0.0
- Modified Principles:
  - [PRINCIPLE_1_NAME] -> I. Modular Hardware Abstraction
  - [PRINCIPLE_2_NAME] -> II. Connectivity & Community First
  - [PRINCIPLE_3_NAME] -> III. Self-Contained Learning Modules
  - [PRINCIPLE_4_NAME] -> IV. Observability & Debugging
  - [PRINCIPLE_5_NAME] -> Removed
- Added Sections: Hardware & Environment, Development Workflow
- Removed Sections: None
- Templates requiring updates:
  - .specify/templates/plan-template.md (✅ updated - added ESP-IDF structure)
  - .specify/templates/tasks-template.md (✅ updated - added ESP-IDF paths)
-->
# ESP-IDF Learning Project Constitution

## Core Principles

### I. Modular Hardware Abstraction
All hardware interactions (GPIO, Peripherals) MUST be decoupled from business logic. Pin definitions and hardware-specific settings SHOULD be configurable via Kconfig (menuconfig) to support various wiring setups and devkits without code changes.

### II. Connectivity & Community First
The project MUST prioritize usage of ESP32-S3's internal WiFi and Bluetooth capabilities. It MUST leverage the ESP Component Registry (IDF Component Manager) to integrate official Espressif libraries (e.g., `esp-dl` for AI, `esp-rainmaker` for cloud) rather than reinventing wheels.

### III. Self-Contained Learning Modules
Each learning topic (e.g., "GPIO Input", "WiFi Station", "AI Face Detection") MUST be implemented as a distinct, self-contained example or component. It should be possible to build and test each module independently or select it via configuration.

### IV. Observability & Debugging
All modules MUST utilize the ESP-IDF Logging library (`ESP_LOGx`) for structured output. Debugging should be accessible via UART (monitor). Crash dumps and error handling MUST be preserved for analysis.

## Hardware & Environment

### Target Platform
- **SoC**: ESP32-S3
- **Framework**: ESP-IDF (v5.x+)
- **Peripherals**: GPIO-connected sensors/actuators, On-board WiFi/BLE.

### Component Management
Dependencies from `github.com/espressif` or the component registry MUST be defined in `idf_component.yml`.

## Development Workflow

### Build & Flash
- Standard `idf.py build`, `idf.py flash`, `idf.py monitor` cycle.
- Configuration via `idf.py menuconfig`.

### Testing
- Manual verification via serial monitor.
- Unit tests (where applicable) using Unity (built-in to IDF).

## Governance

### Amendments
Amendments to this constitution require a PR and consensus. Changes to hardware assumptions must be documented.

### Versioning
Follows Semantic Versioning (MAJOR.MINOR.PATCH).

**Version**: 1.0.0 | **Ratified**: 2025-12-24 | **Last Amended**: 2025-12-24
