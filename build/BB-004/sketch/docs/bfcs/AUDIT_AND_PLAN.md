#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/bfcs/AUDIT_AND_PLAN.md"
# BFCS: auditoría y plan (2026-11-16)

## Punto de partida comprobado

El directorio contiene un único sketch Arduino y 11 controladores/cabeceras bajo `src/`, pruebas C++ con periféricos simulados, documentación e instalaciones de bibliotecas en ZIP. `.git/` está vacío: este directorio no es un checkout Git funcional. No se eliminó ni sustituyó el firmware original.

Herramientas instaladas: arduino-cli 1.5.0; Arduino-ESP32 3.3.12, construido con ESP-IDF 5.5.5 (b774170ff46); IRremote 4.7.1; Adafruit NeoPixel 1.15.5; HT16K33_Lib_For_ESP32 de Keyestudio; ArduinoJson 7.4.3. No hay placa USB identificable conectada en el inventario inicial.

El sketch arranca parado y sin selección IR. `MotorController` usa LEDC/DRV8833; `RoutineController` conserva GREETING/SPIN/DANCE (1–3); `ShowcaseController` añade efectos y escenas 4–6. Matriz con orientación y símbolo NVS, filtro NEC/NEC2, LEDs RGB, buzzer y servo tienen controladores independientes. Las máquinas de estados son no bloqueantes. El watchdog IR es 320 ms; las rutinas IR existentes son temporizadas y autónomas.

| Función | GPIO del firmware existente |
|---|---:|
| Motor izquierdo DIR / PWM | 33 / 26 |
| Motor derecho DIR / PWM | 32 / 25 |
| Matriz SDA / SCL, dirección | 21 / 22, 0x70 |
| IR | 19 |
| RGB (4 píxeles) | 14 |
| Buzzer | 2 |
| Servo S1 | 4 |

## Compatibilidad y restricciones

- Asignación de kits confirmada por el usuario: BB-001 KS5002 y BB-002–004 KE3059. Solo existe un mapa compartido para KS5002/KE3059 en las fuentes. No hay evidencia física de que las cuatro unidades estén cableadas igual. La configuración identifica explícitamente el perfil de cada robot; el técnico debe contrastar esta tabla antes de cargarlo.
- Los LEDs GPIO25/26 pertenecen a **otra placa**, el gateway. En los robots esos pines ya son PWM de motores. Nunca conectar los LEDs del gateway allí.
- Se conserva GPIO2 del buzzer existente; el gateway no usa GPIO2.
- Core 3.3.12 utiliza LEDC por pin. No usar recetas de core 2.x.
- SDK local: `CONFIG_ESP_WIFI_ESPNOW_MAX_ENCRYPT_NUM=7`, `CONFIG_LWIP_MAX_SOCKETS=16`, `CONFIG_HTTPD_WS_SUPPORT=1`. La guía oficial de ESP-IDF 5.5 describe 17 claves compartidas y límite `17 - 7 = 10` para esta configuración; Arduino permite pasar explícitamente `max_connection`. Se configura 10 y se comprueba con `esp_wifi_get_config`; esto **no prueba nueve estaciones reales**.
- Se detectó además `CONFIG_LWIP_DHCPS_MAX_STATION_NUM=8`. Los cuatro robots usan IP fija .11–.14 y el DHCP se reserva a las cinco estaciones de navegador, desde .100. Esto resuelve el límite de concesiones sin recompilar el SDK; no cambia el límite de asociaciones del AP.
- Referencia: https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32/api-guides/wifi.html
- Revisión posterior solicitada: AP abierto, sin contraseña de asociación. HTTP/WS siguen locales sin TLS; se mantienen contraseña admin y HMAC de robots. La compilación actual requiere actualizar gateway y robots; la asociación abierta todavía no se ha probado físicamente.

## Plan incremental

1. Conservar las pruebas del firmware original como regresión (pasaron inicialmente para IDs 1–4).
2. Añadir núcleo portable de sesiones, registro, propiedad y seguridad; protocolo UDP autenticado y versionado; configuración local generada.
3. Gateway SoftAP, LEDs, HTTP/WS con colas acotadas y tarea separada para KDF/administración.
4. Integración optativa en el sketch original, reutilizando escenas 1–3, con watchdog local de red y arbitraje IR/Wi-Fi.
5. Dashboard local adaptable y controles mantenidos; pruebas de políticas, protocolo, integración simulada y compilación de gateway/IDs 1–4.
6. Documentar cableado, flasheo, configuración, diagnóstico y matriz de aceptación. Pruebas físicas en orden: gateway, BB-001, flota, operadores, nueve estaciones/30 minutos. No se puede saltar esa puesta en marcha por haber compilado.
