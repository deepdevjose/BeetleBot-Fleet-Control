# Architecture and extension guide

## Boundaries and concurrency

The root sketch owns robot hardware. Controllers in `src/` implement motors, servos, matrices, lighting and sensing. `RobotConfig.h` contains robot pin mappings and measured profiles. Time-sensitive routines advance using elapsed timestamps and must remain cancellable.

The gateway owns the AP and shared state. `FleetCore` models sessions, ownership and health. `CommandRouter` transports commands; `AuthenticationManager` validates access; `WebServerManager` registers routes; `FirmwareUpdateManager` owns OTA. Browser code never authorizes its own operations.

HTTPD and the router run separately. Hold `gateway::Guard` only for short state reads/writes. Never receive network data, write flash or derive passwords under that lock. Atomic maintenance fields coordinate tasks. Robots must be powered off during OTA.

## Adding functions

Define and validate a command/effect in `src/fleet/`, implement bounded cancellable behavior in the robot controller, and preserve STOP/watchdog semantics. Advertise capability flags for older firmware. Add UI controls and translations, regenerate embedded assets, and test rejection, cancellation and compatibility before physical operation.

## Adding robots

Four robots are supported. Review `RobotCount`, ID parsing, provisioning and generated identities; robot assertions, glyphs and calibrated servo/motion profiles; demonstration arrays and timing; telemetry buffers, AP/socket capacity; browser selectors, layouts, translations and fixtures. Search for fixed four-element arrays and `BB-004` rather than assuming one constant controls everything.

Provision unique IDs and keys. Measure each new board and servo individually. Do not copy calibration solely because hardware looks similar. Validate the expanded fleet in stages and update count-dependent tests and documentation before deployment.

## Generated and private data

Edit `web/` sources and regenerate `WebAssets.h`. Keep `ProvisionedConfig.h` and `config/local.json` private. `build/` holds binaries/evidence. Vendor examples and archives are reference material, not production entry points.
