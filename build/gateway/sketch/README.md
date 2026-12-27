#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/gateway/BFCS_Gateway/README.md"
# BFCS_Gateway

Production firmware for the ESP32-S3 gateway. Build from the repository root with `bash tools/build_firmware.sh gateway`; the robot sketch in the root is a different target. See [OTA maintenance](../../docs/OTA.md).

This directory is part of BFCS. Consult the root README and docs/ARCHITECTURE.md for build targets and module boundaries.

## Contents

- [AuthenticationManager.h](AuthenticationManager.h) — Session cookies, administrator login, request-origin checks and device access.
- [BFCS_Gateway.ino](BFCS_Gateway.ino) — Arduino sketch entry point.
- [CommandRouter.h](CommandRouter.h) — Robot registration, authenticated UDP commands, acknowledgements and STOP delivery.
- [DemoManager.h](DemoManager.h) — Administrator demonstration orchestration and calibration validation.
- [FirmwareUpdateManager.h](FirmwareUpdateManager.h) — Administrator-only HTTP upload, maintenance gating, inactive-slot validation and restart scheduling.
- [FleetTelemetry.h](FleetTelemetry.h) — Public fleet snapshots and role-aware session telemetry.
- [GatewayState.h](GatewayState.h) — Shared state, queues, atomic lifecycle flags and mutex guard.
- [StatusLEDController.h](StatusLEDController.h) — GPIO48 NeoPixel boot and confirmed-robot availability indicator.
- [WebAssets.h](WebAssets.h) — Generated web content. Edit `web/` and run the asset builder; do not edit byte arrays manually.
- [WebServerManager.h](WebServerManager.h) — HTTP routes, static assets and bounded asynchronous WebSocket transmission.
- [WebSocketManager.h](WebSocketManager.h) — Browser command validation, ownership checks and maintenance rejection.
