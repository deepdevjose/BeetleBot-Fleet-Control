#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/bfcs/BUILD_SIZES.md"
# Tamaños de compilación

Arduino-ESP32 3.3.12 / ESP-IDF 5.5.5. El gateway usa ESP32S3 Dev Module con flash de 16 MB, PSRAM OPI de 8 MB y partición de aplicación de 3145728 B. Los robots usan ESP32 Dev Module con partición por defecto de 1310720 B. Valores estáticos del compilador.

| Destino | Flash aplicación (B) | RAM global (B) |
|---|---:|---:|
| Gateway S3, revisión 1.4.1-thriller | 1192279 | 76596 |
| BB-001, revisión 1.3.0-midi | 1018616 | 68072 |
| BB-002, revisión 1.3.0-midi | 1018804 | 68072 |
| BB-003, revisión 1.3.0-midi | 1018804 | 68072 |
| BB-004, revisión 1.3.0-midi | 1018804 | 68072 |

Todos recompilados el 18-11-2026. Gateway y BB-001 cargados; BB-002–004 no se cargaron. El reproductor reserva 16 KiB de RAM por robot para 4096 eventos MIDI.

Los recursos web incluyen dos logos transparentes optimizados, la fotografía real, el QR de acceso, el parser MIDI local y Thriller precargado (81087 B originales, 26294 B comprimidos en flash). El gateway utiliza el 37.9% de la partición de aplicación. La cola de telemetría usa unos 49 KB de PSRAM. La revisión previa registró 173588 B de heap interno libre al arrancar; no es una medición nueva de esta revisión. Los buffers de cola, stacks y Wi-Fi consumen heap adicional durante ejecución.
