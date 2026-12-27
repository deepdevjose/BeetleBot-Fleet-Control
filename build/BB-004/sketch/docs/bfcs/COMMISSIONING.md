#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/bfcs/COMMISSIONING.md"
# Configuración, compilación y puesta en marcha

## Sustitución de BB-004 por un KS5002 (2026-11-21)

La unidad actual BB-004 es un KS5002 con MAC `c0:cd:d6:cb:fb:68`, conectado por CP210x. Sustituye al KE3059 usado antes con ese ID. Su perfil privado es `KS5002-v1`; las claves de red se conservan. El gateway también debe usar este perfil para aceptar su registro.

El servo de esta unidad fue medido por el usuario el 2026-11-23 en GPIO4: **izquierda 1831 µs, centro 1430 µs y derecha 1023 µs**. El usuario confirmó que ya se mueve después de corregir el acceso de calibración manual. El perfil está en `RobotConfig.h`; su revisión 2 evita que una calibración NVS de la unidad anterior lo sustituya. `config/local.json` contiene `servo_enabled: true`; `bash tools/build_firmware.sh 4` habilita el servo automático y el centrado al arrancar en 1430 µs. Los ángulos nominales se limitan a ±30° dentro de los pulsos medidos.

El calibrador USB permite aplicar un pulso seleccionado con **Activar pulso en G4** sin mover primero el deslizador. Conectar solo consulta el estado. En firmware con el servo automático deshabilitado, el primer pulso manual entra en modo diagnóstico sin habilitar ángulos ni guardar límites sin medir. Esos valores nominales nunca sustituyen la calibración medida. Evidencias de la corrección y la carga calibrada en `build/validation/BB-004-servo-calibration-2026-11-23/`.

El respaldo previo de flash y las evidencias de compilación, pruebas, carga, arranque y red se guardan en `build/validation/BB-004-KS5002-2026-11-21/`. El directorio contiene datos privados y no debe publicarse. Mantenga apagada la unidad anterior que conserva el mismo ID.

## Preparación

Entorno compilado: `esp32:esp32` **3.3.12**, ESP-IDF **5.5.5**, placa `esp32:esp32:esp32`, flash 4 MB y partición predeterminada con aplicación de 1.25 MiB. Las dos aplicaciones caben. Instalar IRremote 4.7.1, Adafruit NeoPixel 1.15.5, HT16K33_Lib_For_ESP32 de Keyestudio y ArduinoJson 7.4.3. El gateway usa HTTPD/WebSocket, UDP, NVS y mbedTLS incluidos en el core, sin bibliotecas de servidor adicionales.

```bash
arduino-cli core list
arduino-cli lib list
bash tests/run_tests.sh
bash tests/run_fleet_tests.sh
```

Las pruebas host de red requieren g++, libmbedcrypto de desarrollo, Python 3 y Node.js; ArduinoJson se busca en `$HOME/Arduino/libraries/ArduinoJson/src`. Use `BFCS_ARDUINOJSON_INCLUDE` para otra ubicación.

## Credenciales y perfiles

En este trabajo ya se generó la configuración local. No repita `init` para «compilar»: cambia las claves y rompería el vínculo con los robots. El comando rechaza una configuración existente.

Para una instalación nueva:

```bash
python3 tools/provision.py init --showcase
# O sin --showcase para introducir una contraseña de administrador propia.
```

- `config/local.json`: archivo privado (modo 600), modo de red abierto, canal, hash/sal de administrador y claves HMAC. Los operadores no tienen contraseña.
- `src/fleet/ProvisionedConfig.h`: cabecera privada generada (modo 600); contiene el modo AP abierto, hashes de cuentas y claves de nodos.
- El perfil showcase usa admin / `admin 123`. Cada navegador obtiene una sesión automática de visitante, sin selección de cuenta. El código del firmware no incluye contraseñas de cuentas en texto plano.
- Los dispositivos aparecen dinámicamente en el panel de administración. El bloqueo se aplica a su sesión de navegador y libera su robot. Las sesiones y asignaciones se mantienen en RAM hasta su vencimiento o reinicio.
- Admin se cambia con `python3 tools/provision.py password --user admin`, recompilando el gateway. Su hash/sal provienen de la cabecera actual (1000 iteraciones), evitando interpretar hashes antiguos con otro coste.
- La configuración actual usa `wifi_security: "open"` y `wifi_password: ""`. Edite canal1–11, SSID, perfiles/MAC en el JSON y ejecute `python3 tools/provision.py emit`. Las claves HMAC no se rotan al cambiar el acceso. Las configuraciones antiguas con PSK siguen siendo WPA2 hasta cambiar explícitamente ambos campos de red.
- Para una configuración antigua de120000 iteraciones, ejecute `python3 tools/provision.py migrate-access --showcase` si mantiene la contraseña showcase, o sin `--showcase` para introducir su contraseña actual. Verifica la contraseña anterior antes de derivar el hash nuevo. La migración de esta instalación ya se realizó.
- El gateway utiliza únicamente la cuenta admin provisionada. Las antiguas banderas y reservas NVS quedan fuera del flujo actual. Los símbolos NVS de cada robot conservan su implementación existente.

Claves, configuración privada y `build/` están en `.gitignore`. El directorio actual no tiene historial Git válido; no confíe únicamente en `.gitignore` al copiarlo o comprimirlo. Los binarios contienen claves: no los publique. La raíz `build/` se crea con modo 700.

## Compilar sin cargar

```bash
bash tools/build_firmware.sh all
# También: gateway, robots, 1, 2, 3 o 4
```

Resultados: `build/gateway/` y `build/BB-001/`…`build/BB-004/`. Las fuentes web están en `web/` y los logos/fotografía/QR están en `web/assets/`; el script las comprime de forma determinista en `gateway/BFCS_Gateway/WebAssets.h`. Una modificación web requiere regenerar/recompilar el gateway.

Para compilar el firmware IR habitual sin Wi-Fi:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 .
```

## Estado de la actualización

Después de reconectar e identificar de nuevo el gateway48:e7:29:99:50:38, se cargó **la revisión con AP abierto**, verificando el hash y el arranque `auth=OPEN`. Se comprobó asociación sin contraseña, recursos web y acceso HTTP/WebSocket. **Los cuatro robots siguen pendientes de carga**; sus binarios comparten SSID/modo abierto y conservan las claves HMAC. No use los binarios anteriores con PSK para esta actualización.

Después de la carga, seleccione BeetleBot-Fleet sin contraseña y abra `http://192.168.4.1/`. Si el móvil/portátil conserva el antiguo perfil WPA2, olvide esa conexión guardada y seleccione la red otra vez. Cambiar el idioma/tema del panel no modifica las cuentas ni la identidad del robot.

## Revisión de mando y joystick

Los nuevos binarios de robot `bfcs-1.1.0-joy` añaden DRIVE diferencial sin modificar IR. Hay que cargar los cuatro destinos individuales para usar el joystick; HELLO anuncia su capacidad y el gateway protege frente a modelos de firmware anteriores. La asignación es exclusiva por sesión de navegador y se libera mediante RELEASE, salida o pérdida de conexión. La nueva asignación exige confirmación de STOP.

## Carga controlada, una placa cada vez

**Se cargó únicamente el gateway identificado por el usuario (MAC48:e7:29:99:50:38), con respaldo completo previo y hash verificado. Los cuatro robots siguen pendientes.** Primero identifique si la placa conectada es el gateway o un robot. No use solo el nombre del puerto. Registre etiqueta física, modelo, MAC, ID y perfil en la tabla siguiente.

```bash
arduino-cli board list
# Use la ruta del esptool instalado para consultar chip/MAC sin escribir flash:
python3 -m esptool --port /dev/ttyUSB0 read-mac
```

Si el módulo Python no está instalado, use la herramienta esptool del paquete ESP32 que muestra `arduino-cli compile --verbose`. Su consulta de identidad puede reiniciar la placa; mantenga las ruedas levantadas. Compruebe las instrucciones de esa versión de esptool (`read-mac` / `read_mac`).

Tras identificar y comprobar el cableado, compilar el destino y confirmar que ese directorio corresponde a la placa:

```bash
# Placa CENTRAL adicional solamente:
arduino-cli upload --fqbn esp32:esp32:esp32 --port /dev/ttyUSB0 --input-dir build/gateway --verify gateway/BFCS_Gateway

# BB-001, únicamente con el robot correcto conectado:
arduino-cli upload --fqbn esp32:esp32:esp32 --port /dev/ttyUSB0 --input-dir build/BB-001 --verify .
```

Repita para BB-002…004 cambiando el directorio, e identifique de nuevo la placa antes de cada carga. No use `erase-flash`: borraría símbolos/identidad/configuración. El ID Wi-Fi se guarda en `bfcs-id` al arrancar; si se carga otro ID por error, BFCS rechaza el arranque Wi-Fi y mantiene IR disponible. Para cambiar deliberadamente una identidad, un técnico debe respaldar los datos y borrar **solo** la clave `bfcs-id/id` con una herramienta de mantenimiento revisada.

```bash
arduino-cli monitor --port /dev/ttyUSB0 --config baudrate=115200
```

El gateway debe imprimir la lectura `max_connection=10`, canal, autenticación `OPEN`, intervalo DHCP y disponibilidad HTTP/UDP. Esto verifica configuración de software; no demuestra nueve clientes. El robot imprime su ID y perfil. El registro completado se confirma en el panel y con un STOP reconocido.

| Etiqueta | Kit | MAC comprobada | Pines contrastados | Carga/boot | Prueba física |
|---|---|---|---|---|---|
| Gateway | ESP32-WROOM-32 DevKit V1 | 48:e7:29:99:50:38 (AP termina39) | Pendiente LEDs | PASS carga/boot/AP | LEDs y clientes pendientes |
| BB-001 | KS5002 | Pendiente | Pendiente | Pendiente | Pendiente |
| BB-002 | KE3059 | Pendiente | Pendiente | Pendiente | Pendiente |
| BB-003 | KE3059 | Pendiente | Pendiente | Pendiente | Pendiente |
| BB-004 | KE3059 | Pendiente | Pendiente | Pendiente | Pendiente |

## Orden de validación

Gateway/LEDs → BB-001 con ruedas levantadas → STOP/TTL/rutinas → cada robot por separado → cuatro operadores → nueve estaciones/30 minutos. No hacer la primera prueba de motores en una mesa sin inmovilizar el robot. Documente los resultados en TEST_REPORT.md.

## Integración de funciones

Use `bfcs-1.4.0-product` para las nuevas pantallas y sensores. Los directorios `build/BB-001`…`BB-004` contienen imágenes independientes con el ID y perfil correctos: KS5002 para001 y KE3059 para002–004. Los tutoriales oficiales de ambos kits usan el mismo mapa ESP32; no cargue los sketches Nano de Arduino Code sin adaptación.

Tras cargar cada robot por separado y elevar sus ruedas, confirme HELLO con differential=true, routines63, modes9 y effects65535 (servo y buzzer listos). Compruebe primero sensores sin iniciar un modo: línea negro/blanco en ambos lados, ADC que crece con luz, distancia que cambia al mover un objeto y ausencia de eco mostrada como desconocida. Luego pruebe STOP/OK y pérdida de conexión, servo limitado y efectos, antes de conducir con modos. Ajuste la sensibilidad a la luz con lecturas reales. No presente sensores simulados como calibración física. Las asignaciones activas se mantienen durante la conexión y se liberan al salir.
