#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/bfcs/WIRING_AND_NETWORK.md"
# Cableado y arquitectura

## Gateway ESP32-S3-WROOM-1

Placa identificada el 17-11-2026 con MAC ac:a7:04:e4:14:a8, flash de 16 MB y PSRAM de 8 MB. Compilar como ESP32S3 Dev Module, flash QIO de 16 MB, PSRAM OPI y partición app3M_fat9M_16MB. Alimentación y programación por USB UART.

```text
                  LED VERDE
GPIO4 ── 220–330 Ω ── ánodo A ──|>|── cátodo K ── GND
                  LED ROJO
GPIO5 ── 220–330 Ω ── ánodo A ──|>|── cátodo K ── GND

USB 5 V regulado ── conector USB de la placa gateway
GND de ambos LEDs ── GND de esa misma placa
```

Use una resistencia independiente por LED. La pata larga suele ser ánodo; confirme la polaridad del componente. Las salidas son de 3,3 V. Los LEDs del gateway no van conectados a las placas de los robots. GPIO2 del gateway queda libre.

| Estado | Verde GPIO4 | Rojo GPIO5 |
|---|---|---|
| Inicialización | Intermitente 250 ms | Apagado |
| Gateway listo, cuatro robots saludables | Fijo | Apagado |
| Gateway listo, robot ausente / STOP sin confirmar | Fijo | Intermitente 500 ms |
| Fallo de inicialización/tarea crítica | Apagado | Fijo |

La indicación verde intermitente puede ser breve si el arranque termina rápido; compruébela con el registro serie. No existe un sensor que confirme la luz del LED.

## Robots: conservar el cableado existente

Asignación confirmada por el usuario: BB-001 = KS5002; BB-002, BB-003 y BB-004 = KE3059. Se contrastaron los tutoriales oficiales de KS5002 y KE3059: ambos publican el mismo mapa ESP32. Los ejemplos Nano locales usan otro mapa y no se cargan directamente. Contraste físicamente cada unidad antes de cargar; fuentes y cobertura en [FEATURES.md](FEATURES.md).

| Conexión existente | GPIO / valor |
|---|---|
| DRV8833 izquierdo DIR, PWM | 33, 26 |
| DRV8833 derecho DIR, PWM | 32, 25 |
| Matriz HT16K33 SDA, SCL | 21, 22; I²C 0x70 |
| Receptor IR | 19 |
| SK6812 (4 píxeles), datos | 14 |
| Buzzer pasivo | 2 (existente, conservado) |
| Servo S1, señal | GPIO4. Barrido normal de ±30° nominales. |

| Robot | Izquierda | Centro | Derecha |
|---|---:|---:|---:|
| BB-001 | 1995 µs | 1205 µs | 500 µs |
| BB-002 | 1985 µs | 1141 µs | 500 µs |

Alimentación de motores, servo y electrónica: conservar la distribución original de cada kit y la polaridad de sus baterías. No alimentar motores desde un GPIO ni desde 3V3 del gateway. No hay cables de señal ni conexión de alimentación entre gateway y robots: la comunicación es inalámbrica. La revisión de funciones usa Trig5/Echo18, línea izquierda17/derecha16 y luz izquierda34/derecha35 (ADC1), como publican ambas guías ESP32. Las lecturas y umbrales físicos siguen pendientes de aceptación.

## Red

```mermaid
flowchart TB
    AP["ESP32 gateway · 192.168.4.1\nSoftAP abierto · sin contraseña · canal 6 · máximo configurado 10"]
    PC["Ordenador administrador\nDHCP .100–.110"]
    PH["4 teléfonos operadores\nDHCP .100–.110"]
    B1["BB-001 · KS5002\n192.168.4.11"]
    B2["BB-002 · KE3059\n192.168.4.12"]
    B3["BB-003 · KE3059\n192.168.4.13"]
    B4["BB-004 · KE3059\n192.168.4.14"]
    PC <-->|"HTTP 80 / WebSocket /ws"| AP
    PH <-->|"HTTP 80 / WebSocket /ws"| AP
    AP <-->|"UDP unicast 4210 + HMAC"| B1
    AP <-->|"UDP unicast 4210 + HMAC"| B2
    AP <-->|"UDP unicast 4210 + HMAC"| B3
    AP <-->|"UDP unicast 4210 + HMAC"| B4
```

Los cuatro robots usan IP estática .11–.14, máscara 255.255.255.0 y puerta .1. El DHCP del gateway empieza en .100, fuera de ese intervalo. El core crea un intervalo .100–.110; el SDK tiene **ocho registros DHCP**, de los que se necesitan cinco. El programa comprueba el inicio del intervalo al arrancar. No asigne manualmente otra estación a .11–.14.

La configuración actual usa `WIFI_AUTH_OPEN`, sin contraseña Wi-Fi, y un máximo configurado de diez asociaciones. El arranque verifica modo abierto, contraseña vacía, IP y límite de estaciones leyendo el driver. El cifrado CCMP solo se comprueba si se utiliza la opción WPA2 de una configuración antigua. La asociación abierta se verificó con un portátil real; teléfonos, cuatro robots y nueve estaciones siguen pendientes. El SDK local reserva siete claves de cifrado ESP-NOW, dejando diez de las 17 compartidas para el AP, según la [guía oficial ESP-IDF 5.5](https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32/api-guides/wifi.html). No se utiliza ESP-NOW. Nueve estaciones físicas y estabilidad de radio siguen pendientes de prueba.

Los 16 sockets del SDK se reparten entre HTTPD (9 clientes + 3 internos), UDP de robots y servicios de red. Los robots no mantienen WebSockets; son estaciones Wi-Fi con UDP. No hay router externo, Internet, DNS público ni servicio cloud. El AP no ofrece un portal cautivo: abra la dirección IP.

## Cableado instalado de BB-001

El usuario aclaró que el servo de BB-001 está conectado a GPIO4. RobotConfig.h usa GPIO4 para el cabezal. La interpretación anterior de la etiqueta S2 E:G27 queda corregida. La fotografía del conector ultrasónico confirma las etiquetas S1 E:G18 y S2 E:G5. Las columnas N, E y P corresponden a placas distintas. Falta verificar el extremo del cable en el módulo ultrasónico.
