# tests

Host regression tests and simulated hardware/browser fixtures.

This directory is part of BFCS. Consult the root README and docs/ARCHITECTURE.md for build targets and module boundaries.

## Contents

- [firmware_update_test.cpp](firmware_update_test.cpp) — Production OTA handler tests for authorization, maintenance, interrupted writes and activation.
- [ota_ui_test.cjs](ota_ui_test.cjs) — Portal upload behavior and server-error handling.
- [ota_fakes/](ota_fakes/README.md) — Deterministic substitutes; no real flash or network validation.
- [autonomy_regression_test.cpp](autonomy_regression_test.cpp) — Source, configuration or supporting asset.
- [build_assets_preset_test.py](build_assets_preset_test.py) — Source, configuration or supporting asset.
- [dashboard_auth_test.cjs](dashboard_auth_test.cjs) — Source, configuration or supporting asset.
- [demo_measurements_test.cpp](demo_measurements_test.cpp) — Source, configuration or supporting asset.
- [demo_test.cpp](demo_test.cpp) — Source, configuration or supporting asset.
- [demo_test_protocol_test.cpp](demo_test_protocol_test.cpp) — Source, configuration or supporting asset.
- [demo_trial_test.cpp](demo_trial_test.cpp) — Source, configuration or supporting asset.
- [fakes/](fakes/README.md) — Subdirectory documentation.
- [firmware_test.cpp](firmware_test.cpp) — Source, configuration or supporting asset.
- [fleet_core_test.cpp](fleet_core_test.cpp) — Source, configuration or supporting asset.
- [i18n_test.cjs](i18n_test.cjs) — Source, configuration or supporting asset.
- [joystick_test.cjs](joystick_test.cjs) — Source, configuration or supporting asset.
- [manual_turn_test.cpp](manual_turn_test.cpp) — Source, configuration or supporting asset.
- [matrix_rotation_test.cpp](matrix_rotation_test.cpp) — Source, configuration or supporting asset.
- [midi_player_test.cpp](midi_player_test.cpp) — Source, configuration or supporting asset.
- [midi_test.cjs](midi_test.cjs) — Source, configuration or supporting asset.
- [mock_gateway.py](mock_gateway.py) — Source, configuration or supporting asset.
- [motion_calibration_test.cpp](motion_calibration_test.cpp) — Source, configuration or supporting asset.
- [motion_console_test.cpp](motion_console_test.cpp) — Source, configuration or supporting asset.
- [neo_test.cpp](neo_test.cpp) — Source, configuration or supporting asset.
- [ownership_ui_test.cjs](ownership_ui_test.cjs) — Source, configuration or supporting asset.
- [product_effects_test.cpp](product_effects_test.cpp) — Source, configuration or supporting asset.
- [product_ui_test.cjs](product_ui_test.cjs) — Source, configuration or supporting asset.
- [provisioning_test.py](provisioning_test.py) — Source, configuration or supporting asset.
- [radar_servo_test.cpp](radar_servo_test.cpp) — Source, configuration or supporting asset.
- [robot_functions_test.cpp](robot_functions_test.cpp) — Source, configuration or supporting asset.
- [robot_network_test.cpp](robot_network_test.cpp) — Source, configuration or supporting asset.
- [run_fleet_tests.sh](run_fleet_tests.sh) — Source, configuration or supporting asset.
- [run_tests.sh](run_tests.sh) — Source, configuration or supporting asset.
- [servo_disabled_test.cpp](servo_disabled_test.cpp) — Source, configuration or supporting asset.
- [showcase_frames_test.cpp](showcase_frames_test.cpp) — Source, configuration or supporting asset.
- [wire_protocol_test.cpp](wire_protocol_test.cpp) — Source, configuration or supporting asset.
