# OTA host substitutes

`esp_ota_ops.h` supplies deterministic HTTP, session, fleet and flash substitutes for `../firmware_update_test.cpp`. These substitutes compile the production upload handler on the host; they do not validate actual flash contents, ESP32 timing or network transport. Real-image validation is delegated to ESP-IDF and requires hardware acceptance.
