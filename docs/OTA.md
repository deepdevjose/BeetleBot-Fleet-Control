# Portal firmware update contract

## Scope

The gateway accepts `build/gateway/BFCS_Gateway.ino.bin` produced by `bash tools/build_firmware.sh gateway`. Do not upload merged images, bootloaders, partition tables, robot firmware or the LED test. Compatible releases retain `BFCS_GATEWAY_IMAGE_V1`; this marker detects accidental target mistakes, not publisher identity.

Install the initial gateway release by USB with `app3M_fat9M_16MB`: two 3 MiB application slots and OTA metadata. OTA does not change partitions or migrate NVS schemas. Robot updates remain USB-based.

## HTTP interface

`POST /api/firmware` accepts raw bytes, `Content-Type: application/octet-stream`, `X-BFCS: 1`, the portal's origin and an administrator cookie. Multipart uploads are unsupported. Authorization is checked before writing, during reception and before activation. Hidden controls are not an authorization boundary.

The gateway must be ready with no active demonstration, healthy robots or robot assignments. Switch off robot power before maintenance. Browser control requests are blocked during the transaction. HTTPD receives bounded 2 KiB chunks with a 120-second transaction deadline and a server receive timeout; no flash or socket operation runs under the fleet mutex.

ESP-IDF writes the inactive slot and validates the complete application before selecting the boot partition. A failed transaction aborts and closes the connection without selecting the new image. Success returns `UPDATE_ACCEPTED_REBOOTING` and schedules a restart two seconds later. See [Espressif OTA API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/ota.html).

## Recovery and limitations

After a connection loss, reconnect and check the gateway before retrying. Keep a known-good USB build available. If an accepted application fails to start, recover over USB with the matching target and partition layout. Automatic post-boot rollback is not configured or claimed.

HTTP and the laboratory AP may be unencrypted. Session authorization does not supply encrypted transport or signed firmware. Deployment beyond a controlled lab requires a separate design for transport protection, firmware signing and credential management. Never publish private provisioning or compiled images containing secrets.

## Hardware release checks

Verify rejection of visitors, missing cookies, foreign origins, expired sessions, connected robots, active demonstrations, oversized files, wrong-target files and truncated images. Disconnect a client during upload and verify the original image still starts. Then complete an administrator upload, observe the reboot and check the firmware reported by `/api/fleet`. Test power interruption with USB recovery available. Record physical checks separately from simulated tests.
