# Contributing

Use formal English for new documentation, identifiers and explanatory comments. Preserve existing translations and historical measurement records. Keep changes focused; avoid unrelated formatting of hardware code.

Document interfaces with purpose, units, valid ranges, ownership/thread context, side effects and failure behavior. Use Doxygen comments for public C++ interfaces when these details matter, JSDoc for JavaScript and docstrings for Python. Explain constraints instead of repeating assignments. Label unverified hardware assumptions.

Update directory documentation and protocol/architecture guides when adding modules. Keep generated assets, private credentials and experiments separate from maintained source. Retain third-party licence notices; do not assign an invented project-wide licence to bundled vendor material.

Run relevant host tests and target builds. Authentication changes require unauthorized and authorized cases. For physical checks, record board identity, firmware revision, procedure, observation and limitations. Compilation is not physical acceptance.

Follow `docs/OTA.md` for releases. Preserve the compatibility marker and partition contract, or document a USB migration. Never commit private provisioning or binaries containing credentials.
