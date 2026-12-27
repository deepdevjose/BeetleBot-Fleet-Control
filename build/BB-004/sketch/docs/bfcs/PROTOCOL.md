#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/bfcs/PROTOCOL.md"
# Protocolo BFCS v1 y límites de seguridad

## Servicios y límites

Desde gateway-1.4.0-midi, `ACTIVITY` renueva un reloj separado del heartbeat. PING y LEASE no renuevan actividad; las órdenes de conducción/efectos aceptadas sí. Tras 60000 ms sin actividad del propietario se libera la reserva y se solicita STOP con `farewell:true`. El robot para primero y reproduce una despedida no bloqueante. La sesión de visitante queda invalidada para autenticación y CLAIM; FLEET incluye `control_expired` para cerrar su mando sin recarga. Admin conserva el acceso al panel. La barrera de ACK de STOP sigue vigente antes de una nueva reserva.

Desde bfcs-1.3.0-midi se anuncian los bits de efectos 11–13: `MIDI_BEGIN` (`value`: cantidad 1–4096), `MIDI_CHUNK` (`value`: offset, `duration_ms`: cantidad 1–16, `notes`: hex minúsculas de 4 bytes/evento) y `MIDI_PLAY` (`value:0`). Cada evento contiene frecuencia y duración uint16 big-endian: frecuencia 0 para silencio o 100–3000 Hz, duración 10–10000 ms. El total no supera 300000 ms. La carga debe ser contigua; retransmitir un bloque ya cargado exige datos idénticos. La telemetría firmada publica `mr` (recibidos), `mc` (total), `mp` (reproduciendo); la web los recibe como `midi_received`, `midi_count`, `midi_playing`. RESULT incluye `command_sequence`, y la web espera ACK de esa secuencia más el progreso esperado antes del siguiente bloque. STOP y BEEP 0 cancelan la reproducción. Los campos nuevos de STOP y telemetría son opcionales para compatibilidad con robots anteriores.

HTTP TCP80 para assets/autenticación, WebSocket `/ws` en el mismo puerto y UDP unicast4210 en ambas direcciones. Todo reside en el ESP32. UDP hasta 1023 bytes; cuerpo autenticado hasta 639 bytes; JSON con profundidad máxima 3. WebSocket de texto, sin fragmentación, hasta 383 bytes; profundidad máxima 2.

Gateway: 4 registros, una cuenta admin, 12 slots de sesión automática con un slot disponible para admin, 32 eventos en anillo (últimos 12 enviados), cola normal 16, cola prioritaria 8, cola de salida 6, cola KDF 2. Sin colas que crezcan durante el uso.

`FleetCore` contiene registro, sesiones y propiedad sin I/O ni asignaciones dinámicas. El router es el único ejecutor de órdenes; HTTP y autenticación acceden al estado con un mutex breve. Los envíos HTTP no mantienen ese mutex. HTTPD, envío WebSocket, KDF y LEDs tienen tareas separadas. Los sockets UDP del gateway son no bloqueantes. Los JSON son asignaciones transitorias limitadas por el tamaño validado del paquete.

## UDP autenticado

```json
{"body":"{\"version\":1,\"type\":\"COMMAND\",...}","mac":"64 caracteres hex minúsculos"}
```

`mac = HMAC-SHA256(clave individual de 32 bytes, bytes UTF-8 exactos de body)`. No se normaliza/reordena el JSON antes de verificar. La MAC se compara sin salida anticipada. Cada robot tiene una clave distinta. La autenticación precede a la interpretación de campos. No existe broadcast de movimiento.

Todas las tramas incluyen `version:1`, `type`, `robot_id` exacto BB-001…004 y nonce `boot` de 8 bytes/16 caracteres hex generado al arrancar. Los campos numéricos se validan por tipo/rango; no se aceptan números como cadenas. El puerto/IP de origen se verifica además de HMAC.

### Registro y recuperación

1. El robot envía `HELLO` inmediatamente y cada 1000 ms: ID, boot, secuencia de HELLO, `hello_sequence`, `clock_ms`, firmware, perfil, IP, MAC y bitmask `routines:7` (rutinas 1,2,3).
2. El gateway comprueba clave del ID, perfil configurado, MAC si está fijada, e IP anunciada contra el remitente. Una identidad/boot/IP nueva libera la asignación, exige STOP y genera `epoch` aleatorio de 8 bytes. No considera al robot saludable todavía.
3. Responde `WELCOME` firmado con ID, boot, epoch y `hello_sequence` eco. El robot solo acepta la respuesta de su último HELLO y dentro de 400 ms de haberlo enviado. Cambiar epoch detiene motores y reinicia el filtro de secuencias; repetir el mismo epoch no reinicia ese filtro.
4. El robot responde `STATUS` con epoch. Solo la telemetría autenticada y con secuencia creciente confirma conectividad.
5. El gateway envía STOP y mantiene una barrera de seguridad hasta recibir su ACK. Entonces puede ofrecer control. Ni un HELLO aislado ni un IP asociado al AP bastan para habilitar motores.

Una reproducción de un registro antiguo no habilita movimiento: se exige responder al epoch nuevo y reconocer STOP. Puede causar degradación de disponibilidad si se ha comprometido la clave del robot; regenere esa clave durante mantenimiento. La seguridad de acceso físico a firmware/NVS queda fuera de la autenticación de radio.

### Órdenes

Ejemplo del cuerpo, firmado dentro de la envoltura:

```json
{"version":1,"type":"COMMAND","robot_id":"BB-001","boot":"0123456789abcdef","epoch":"fedcba9876543210","sequence":152,"command":"MOVE","direction":"FORWARD","speed":100,"ttl_ms":250,"deadline_ms":12500}
```

- `sequence`: uint32 distinto de cero; orden mediante diferencia serial con signo, tolerando rollover. Se reinicia solo al negociar un epoch nuevo. El robot rechaza secuencias antiguas; un duplicado se reconoce sin ejecutar ni renovar el permiso.
- `deadline_ms`: límite en el reloj monotónico del robot, nunca hora de calendario. El gateway toma el último `clock_ms` recibido y suma el tiempo local transcurrido más TTL. La demora de esa telemetría hace la orden más conservadora. No requiere NTP ni Internet.
- TTL 50–300 ms; gateway usa 250 ms. Se rechazan límites vencidos o más lejanos que TTL/300 ms. El watchdog local también impone un máximo de 500 ms desde la última orden aceptada; normalmente detiene a 250 ms por TTL.
- `DRIVE`: `left` y `right` enteros firmados entre−160 y160 (esfuerzo de cada rueda), incluidos cero y signos opuestos para pivotes. Los valores se validan en gateway, parser UDP y watchdog local, y están cubiertos por HMAC. Solo se enruta a robots cuyo HELLO anuncia `differential:true` (`bfcs-1.1.0-joy`). Mismos TTL250 ms, secuencias, STOP y watchdog que MOVE. El joystick tiene zona muerta radial12%, crecimiento de velocidad según radio y normalización que mantiene ambas ruedas dentro del límite.
- `MOVE`: FORWARD, BACKWARD, LEFT o RIGHT; `speed` entero1–160; el mando heredado usa20–160 y el joystick proporcional permite esfuerzo0–160 por rueda. El código del robot convierte esfuerzo efectivo a PWM inverso `255 - esfuerzo` para DRV8833. No cambia los valores ni rampas IR existentes.
- `ROUTINE`: `routine` entero 1–3; inicia el `ShowcaseController` y `RoutineController` originales. Las rutinas usan sus valores originales (esfuerzos hasta 150/255), dentro del máximo de red.
- `LEASE`: renueva únicamente una rutina o modo automático activo y con permiso vigente; nunca inicia ni resucita una rutina/modo caducado o detenida con OK IR.
- `STOP`: cancela rutina, animación y motor. Su secuencia bloquea movimientos anteriores que lleguen tarde. Tiene prioridad en el gateway; se vuelve a emitir si falta confirmación.

STOP y ROUTINE se retransmiten con **el mismo paquete/secuencia/deadline**, a 70 y 140 ms, sin extender vigencia. Si falta ACK al acabar el TTL, se bloquea el mando, se conserva la reserva y se envía un STOP nuevo. MOVE/DRIVE/LEASE no se retransmiten; el navegador produce órdenes nuevas cada 100 ms. Una pérdida continua termina en parada local. El ACK comunica OK, DUPLICATE o REJECTED e incluye secuencia de orden, estado y telemetría; un ACK de STOP válido retira la barrera de seguridad.

`STATUS` sale cada 100 ms; ACK también lleva telemetría. Sus secuencias son independientes de HELLO. Campos: reloj, último comando, movimiento **ordenado** (sin encoders), rutina, heap/min_heap, mínimo de stack libre y contador de paradas de watchdog. El gateway valida boot/epoch/IP y descarta telemetría repetida o reordenada. Tras1200 ms sin telemetría válida, el robot queda offline, libera su propietario y debe confirmar STOP para volver a estar disponible.

## Vista pública

`GET /api/fleet` entrega estado de cuatro robots y salud básica. Es público para las estaciones del AP y se consulta cada1 s mientras se observa la galería. Nunca contiene sesiones detalladas, tokens, tickets ni eventos de administración. No asigna robots ni crea slots de sesión. Los controles continúan autorizándose en el gateway.

## HTTP, cuentas y sesiones

- `POST /api/session` con `{}` crea o recupera una sesión automática mediante cookie. Cada navegador recibe una identidad distinta. Un dispositivo bloqueado recibe DEVICE_BLOCKED. Los visitantes mantienen la galería mediante HTTP y abren WebSocket al pulsar Conducir.
- `POST /api/login` recibe `{username,password}` exclusivamente para admin. Exige Content-Type application/json, X-BFCS1 y Origin/Host de http://192.168.4.1. Admin usa PBKDF2-HMAC-SHA256 con1000 iteraciones, sal16 bytes y hash32. El trabajo asíncrono conserva prioridad idle.
- `POST /api/logout` revoca la sesión y elimina su cookie. Los POST anteriores usan las mismas comprobaciones de origen y formato.
- Límite de 5 intentos por IP/60 s y 20 globales/60 s. Tabla acotada a 16 IP, rechaza cuando no hay slot disponible; no expulsa una IP que esté siendo limitada.
- Éxito: cookie `bfcs` con token aleatorio de 32 bytes, HttpOnly, SameSite=Strict y Path=/. Caducidad absoluta 30 minutos; cookies sin Secure porque el servicio requerido es HTTP local. Los tokens no van en URL ni localStorage.
- `GET /api/me`: consulta pública del estado de sesión. Devuelve HTTP200 con `authenticated:false` si falta la cookie o está vencida; con cookie vigente añade `authenticated:true`, usuario, rol y reloj. No expone datos de cuenta sin autenticación. WebSocket y acciones protegidas siguen rechazando sesiones inválidas.
- `POST /api/accounts` requiere admin y `{session_id,user,enabled}`. El nombre debe coincidir con el slot actual para impedir modificar una sesión reutilizada. Deshabilitar invalida el acceso y libera sus robots con barrera STOP. Rehabilitar permite volver a usar la cookie vigente.
- Una cookie admite un socket activo. El ticket de un segundo tab se rechaza mientras siga conectado el primero. Admin puede sustituir su sesión previa.

Por petición del usuario, el AP actual es abierto: cualquiera dentro del alcance puede asociarse sin contraseña Wi-Fi. HTTP/WS no cifran el tráfico. El dashboard es público, los visitantes reciben sesiones automáticas, admin mantiene su contraseña y los robots siguen autenticando paquetes mediante HMAC. El cambio no altera los TTL, la propiedad exclusiva ni la barrera STOP. Esta entrega se utiliza como red local de laboratorio. La rotación de claves/cuentas y el acceso físico siguen siendo responsabilidad de la puesta en marcha.

## WebSocket y autorización

La sesión HTTP conserva cookie HttpOnly/SameSite. `/api/me` entrega `ws_ticket` aleatorio de16 bytes solo con cookie válida y sin socket activo. La primera trama WebSocket debe ser `{version:1,action:"AUTH",ticket:"..."}`. El gateway consume ese ticket una sola vez, verifica vigencia5 s y habilitación del usuario, vincula el socket y responde AUTH_OK. Solo entonces se aceptan PING/órdenes o se envía telemetría privada. No se exponen tokens de sesión en JavaScript ni URL.

El [SDK ESP-IDF5.5.5](https://github.com/espressif/esp-idf/blob/v5.5.5/components/esp_http_server/src/httpd_uri.c) procesa el upgrade antes del handler normal y su biblioteca precompilada no incluye callbacks pre/post-handshake. Por eso la autenticación de aplicación se realiza en la primera trama: un transporte sin ticket puede abrirse, pero cualquier intento de acción lo cierra sin crear sesión de control ni enviar FLEET/PONG. Los clientes públicos usan HTTP y no abren WebSocket.

Cada conexión recibe un número interno para evitar que el cierre retrasado de un descriptor reutilizado libere una conexión nueva.

```json
{"version":1,"sequence":10,"at_ms":12345,"action":"MOVE","robot_id":"BB-001","direction":"FORWARD","speed":100}
```

Toda acción exige sesión válida, socket vinculado, secuencia creciente y `at_ms` basado en el reloj recibido del gateway. Edad máxima 250 ms (tolerancia de adelanto 50 ms); máximo 200 ms dentro de la cola. La UI estima el desfase con PONG y RTT. STOP/LOCK/STOP_ALL/RELEASE/LOGOUT entran en una cola prioritaria. Saturar una cola cierra/revoca el control de esa conexión; nunca se renueva movimiento con tráfico inválido.

| Acción | Operador | Administrador |
|---|---|---|
| PING, LOGOUT, ver flota | Sí | Sí |
| CLAIM | Robot disponible para sí mismo | Para sí o `session_id` conectado |
| MOVE, DRIVE, MODE, EFFECT, ROUTINE, LEASE | Solo robot propio | Solo robot propio; reclamar antes de conducir |
| STOP | Robot propio | Cualquier robot |
| LOCK / UNLOCK | Bloquea/activa su mando; UNLOCK exige ACK STOP | Su mando propio |
| RELEASE | Libera su robot y solicita STOP | Libera cualquier robot y solicita STOP |
| STOP_ALL | Rechazado | Para y libera todos |
| Cuentas/eventos/sesiones detalladas | Rechazado/no enviados | Sí |

Las asignaciones se vinculan al slot y a la conexión de sesión. RELEASE del propietario/admin, desconexión, heartbeat vencido, caducidad, bloqueo de dispositivo o robot offline libera la unidad y activa STOP. La siguiente reclamación exige su ACK. Las asignaciones se mantienen en RAM.

Las peticiones de login tienen un límite de espera de8 s en el navegador (5 s para consulta de sesión); cualquier fallo recupera el botón y muestra un mensaje. PING/PONG cada 100 ms; FLEET cada 500 ms. FLEET no contiene tokens ni credenciales. El navegador cancela al soltar, perder captura/tocar fuera de contexto, perder foco, ocultar página, cerrar socket o detectar PONG ausente durante 350 ms. Reabrir conexión nunca reanuda movimiento automáticamente.

## Mediciones

`ack_rtt_ms` es ida y vuelta gateway→robot→gateway del ACK reconocido, no latencia de rueda física. El RTT WebSocket se mide con performance.now/PING/PONG en ese navegador. Heap y stack vienen de las APIs del ESP32; no son memoria estimada a partir de compilación. `sequence_gaps` detecta huecos/reordenación observados: no es una medida exacta de pérdida de paquetes en ambos sentidos. Capturar ambos extremos o realizar una campaña de tráfico contabilizado para medir pérdida real.

El panel admin registra hasta 3601 muestras (~30 minutos a 500 ms) y exporta JSON con reloj, RTT, contadores y recursos. Sin campaña no genera cifras inventadas. Reinicios, estación real asociada, recuperación y latencia física se deben anotar/cotejar por separado en el informe.

## Funciones de robot v1.2

HELLO mantiene `version:1`, perfil y HMAC; añade `features:1`, `modes` (LINE en bit0 y LIGHT en bit3; bits1/2 retirados), `effects` (bits COLOR/RAINBOW/CHASE/BLINK/OFF/BEEP/MELODY/SYMBOL/MATRIX/SERVO/BRIGHTNESS/MIDI_BEGIN/MIDI_CHUNK/MIDI_PLAY/ANIMATION/SOUND) y `routines:63`. Las versiones sin esos campos se registran como antes y no reciben MODE/EFFECT. El robot anuncia LINE/LIGHT independientemente del servo; si este no inicia, omite el efecto SERVO.

- `MODE`: `{mode:"LINE"|"LIGHT",speed:20..160,threshold:0..4095}`. Gateway verifica capacidad y propietario. El robot inicia la máquina de estados y exige LEASE como una rutina. No se restablecen temporizadores/fases con cada LEASE.
- `EFFECT`: `{effect:"...",value:entero,duration_ms:0..1000}`. COLOR/CHASE/BLINK admiten RGB24 bits; BEEP admite0 o100..3000Hz con duración40..1000ms; SYMBOL0..3; SERVO−45..45; BRIGHTNESS0..15. RAINBOW/OFF/MELODY/MATRIX requieren value0. MATRIX añade exactamente16 dígitos hex minúsculos para ocho filas. Se validan tipos y rangos también en el robot.
- EFFECT actualiza la barrera antirrepetición sin renovar la vigencia de motores. MODE, EFFECT y ROUTINE usan ACK/reintentos acotados; una orden importante nueva no sobrescribe otra pendiente, salvo STOP. Si falla el enrutamiento, la UI detiene su intención activa.
- STATUS/ACK añaden modo y snapshot compacto `s` (ready,ok,cm,age,angle,ll,lr,al,ar) y último código IR. Se validan eco2–400cm, edad<250ms si válido, ángulo±45°, bools de línea y ADC0–4095. La vista pública convierte esos campos a nombres legibles y null cuando no hay distancia válida.
- Cuerpos firmados permanecen limitados a639 bytes y datagramas a1023. La prueba del adaptador recorre todos los paquetes generados y verifica que el snapshot con contadores32 bits completos también cabe.

La descripción funcional y las fuentes de pinout de ambos kits están en [FEATURES.md](FEATURES.md).

### Revisión producto21-11-2026

`AVOID` y `FOLLOW` están retirados y se rechazan en parser/watchdog; máscara de modos9 (bits0/3). Los IDs de efectos0–13 se conservan. Se añaden14=`ANIMATION`,15=`SOUND`; máscara completa65535. `ANIMATION.value` empaqueta `(programa << 24) | RGB`, programas1–6: respiración, cometa, patrulla, fuego, destellos, aurora. `SOUND.value`:0 silencio;1–9 hola, éxito, notificación, robot, arcade, alarma, subir de nivel, calma, cuenta atrás. Ambas extensiones usan el mismo sobre firmado y límites de tiempo; no extienden el permiso de movimiento. La UI comprueba cada bit de capacidad antes de ofrecerlos.
