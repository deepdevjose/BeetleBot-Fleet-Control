#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/bfcs/TEST_REPORT.md"
# Informe de validación BFCS

## Demo test individual desde Administración, 2026-11-24

Se añadió DEMO_TEST_START, exclusivo del administrador, con ID y MAC exactos, un paso explícito, permiso de movimiento booleano y seis tiempos enteros de 100–6000 ms. La prueba admite un solo robot actualizado aunque los otros tres estén apagados. Reutiliza fotogramas de la coreografía común para reversa, giro por parejas, saludo, vuelta al frente, saludo al público, solo de su identidad, avance, animaciones y secuencia individual; añade giros aislados de 45° y 90° por sentido. La secuencia individual conserva el solo propio y el final de respiración completo, omitiendo las esperas por los otros solos. ANIMATIONS rechaza movimiento.

El coordinador limita al elegido las órdenes, STOP inicial, barreras ACK y efectos de cierre. Conserva TTL de 250 ms, neutral al terminar cada movimiento y abortos por IR, watchdog, pérdida de conexión, retraso o cambio de MAC/boot/epoch. Una reinscripción durante la limpieza impide enviar efectos a la nueva identidad y conserva un aborto anterior. Las pruebas nativas cubren los 13 pasos para los cuatro índices con peers offline, aislamiento, fotogramas originales, tiempos independientes, exclusión global, fallos y rollover. El parser probado con ArduinoJson real rechaza tipos incorrectos, desbordamientos, NUL incrustado y tamaños/rangos inválidos sin cambiar la solicitud previa. La solicitud máxima representativa ocupa 215 bytes, frente al límite de 384.

La interfaz mantiene borradores por MAC, seis tiempos con ajustes de 1/10 ms, centímetros opcionales, guardado explícito y validación física declarada por el usuario. Guardar actualiza el perfil que utiliza la Demo conjunta en ese navegador; se puede exportar como JSON. Cambiar de robot, recibir telemetría, importar y reconectar no inicia movimiento ni borra un borrador. Durante la ejecución se bloquea la edición y el botón Detener prueba permanece visible en móvil. Se verificaron escritorio de 1440 px y móvil de 390 px, sin desbordamiento horizontal y sin errores de consola; el inicio y STOP de la prueba individual se comprobaron con un fixture explícitamente simulado y otros tres robots offline. Capturas en `output/playwright/demo-test-*.png`.

Pasó la suite `tests/run_fleet_tests.sh`, incluidos los nuevos tests de plan/protocolo e interfaz, además de la regresión UI final tras fijar el STOP visible. Se compiló el gateway y se identificó el ESP32-S3 `ac:a7:04:e4:14:a8` mediante USB-Serial/JTAG nativo. La carga de `gateway-1.8.0-demo-test` verificó el hash de escritura. En Wi-Fi real, el firmware anunció Demo test, los cuatro assets servidos coincidieron con las fuentes preparadas y las solicitudes DEMO_TEST_START, DEMO_START y DEMO_STOP de un visitante fueron rechazadas con ADMIN_REQUIRED. Se restauró la red previa del ordenador. No se inició una prueba válida ni se envió movimiento físico; en esa comprobación los cuatro carritos estaban offline. Sus firmwares Demo 2 del 2026-11-23 se mantienen compatibles. La precisión real de cada perfil requiere la medición del usuario: el ciclo de unos 20 ms y Wi-Fi no garantizan resolución física de 1 ms ni precisión milimétrica. Evidencia en `build/validation/demo-test-2026-11-24/`.

## Perfil común de prueba y actualización de las cuatro unidades, 2026-11-23

El usuario midió en BB-001 600 ms para 45° y 1100 ms para 90°, en ambos sentidos, y 700 ms para 10 cm tanto de avance como de reversa, con retorno a su posición. Por petición explícita se copió ese perfil a las cuatro MAC actuales: BB-001 figura como medido y BB-002–004 como copias provisionales pendientes de validación. El JSON canónico es `config/motion_calibration.json`; se incorpora al script web al compilar. El botón de administrador **Cargar perfil de prueba** importa explícitamente esos valores, conserva un perfil completo independiente existente y no activa ni arranca movimiento. Se conserva la procedencia al importar, guardar y mostrar la tabla.

Pasaron las pruebas de preparación del asset, importación explícita, conservación de medidas independientes, MAC, procedencia, traducciones, Dashboard y Ownership. Auditoría independiente confirmó orden de tiempos, potencias y uso real de 700 ms en la ruta medida, con 81,2 s de coreografía nominal. No es una medición física del conjunto.

Se compiló y cargó con verificación el gateway `gateway-1.7.1-trial-profile`; una lectura real por Wi-Fi confirmó que el HTML y el script preparado servido coinciden con las fuentes y el JSON canónico de cuatro unidades. Se restauró la red previa del ordenador. BB-002, BB-003 y BB-004 se identificaron de nuevo por MAC y se cargaron con verificación; sus arranques confirmaron `bfcs-1.6.0-motion`, consola MOTION inactiva y PWM de ruedas cero. BB-001 ya tenía esa revisión. BB-002 conserva O, BB-003 T y BB-004 conserva el servo 1831/1430/1023 µs. La prueba física con los cuatro y los valores copiados queda pendiente del usuario. Evidencia en `build/validation/shared-motion-profile-2026-11-23/`.

## Calibración de ruedas y estabilidad de Demo, 2026-11-23

Se corrigió un fallo reproducible en software: DRIVE(0,0) armaba un permiso motor y podía sumar un corte de watchdog con las ruedas paradas. Ahora el neutro desactiva ese permiso, conservando secuencia y TTL de los movimientos reales; la Demo visual no envía DRIVE. Se deduplican tramas de matriz/brillo y se eliminan tonos cero redundantes. La simulación de 61,4 s bajó de 7888 a 1805 órdenes del gateway; no mide la radio física. El router toma timestamp por datagrama y selecciona la clave HMAC por IP registrada sin omitir firma ni ID autenticado.

Se añadió la consola USB MOTION: ensayos explícitos de 100–5000 ms con reloj local, latido de 500 ms, replay protection, STOP/OK IR y aborto ante órdenes de red. El parser rechaza signos y overflow antes de mover. La herramienta local en 8790 reconoce ID/MAC sin mover, mantiene latidos solo con navegador presente y USB reciente, y permite guardar únicamente resultados DONE confirmados por el usuario. Nueve pruebas con pseudoterminales pasaron, además de suites IR, red, Demo, importación y coreografía medida. La interfaz fue revisada en escritorio y móvil.

El gateway S3 `ac:a7:04:e4:14:a8` quedó cargado como `gateway-1.7.0-calibration`, con hash verificado, y BB-001 `c0:cd:d6:cb:fc:cc` como `bfcs-1.6.0-motion`, conservando I al arrancar. La conexión USB real devolvió identidad e inactividad correctas. No se ejecutaron ensayos físicos de ruedas durante esta entrega: el usuario prefirió medir primero el robot 1. BB-002–004 tienen sus binarios compilados; requieren carga posterior.

La comprobación real del AP tomó 30 muestras de lectura durante unos 30 segundos, sin reinicio del reloj, errores de envío, colas descartadas ni ACK vencidos. No fue una Demo conjunta y no demuestra resuelta la caída histórica del AP. La telemetría incorpora el motivo de reinicio para diagnosticar una recurrencia. Evidencias y comparación del scheduler en `build/validation/motion-calibration-2026-11-23/`.

## Servo de BB-004 en GPIO4, 2026-11-23

La configuración de reemplazo deshabilitaba también los pulsos manuales USB, impidiendo calibrar el servo. Se separó el ajuste manual del funcionamiento automático: el primer pulso explícito permite diagnosticar un servo deshabilitado, sin activar rutinas, ángulos ni guardado de límites nominales. Conectar el calibrador sigue consultando únicamente el estado. Se añadió **Activar pulso en G4** para aplicar el valor seleccionado sin mover el deslizador.

En el KS5002 `c0:cd:d6:cb:fb:68` se verificó la carga, el arranque sin PWM automático y la respuesta real a 1500 → 1510 → 1500 µs desde la interfaz USB. El usuario confirmó que ya se mueve y midió **izquierda 1831 µs, centro 1430 µs, derecha 1023 µs**. Esos valores sustituyen el perfil de la unidad anterior y su revisión NVS es 2. Se habilitó el centrado automático en 1430 µs. Los límites mecánicos fueron indicados por el usuario; el firmware no dispone de realimentación de posición.

Pruebas host aprobadas: no activar PWM al conectar, entrada de calibración solo mediante pulso explícito, conservación del último pulso al reactivar, rechazo de ángulos/rutinas/guardado durante el diagnóstico, migración desde la calibración anterior, IR, red y protocolo del calibrador. Evidencias en `build/validation/BB-004-servo-calibration-2026-11-23/`.

## Distribución corregida de controles,21-11-2026

Los movimientos numerados1–6 vuelven a Mando junto al joystick, con su toggle conservado. Automático contiene únicamente línea y luz. Comprobado en Chromium a390 y1440px; captura móvil revisada. HTML/CSS cargados en el gateway S3 con MAC comprobada y escritura verificada, y comparados por hash con las fuentes servidas por la placa. No cambió el firmware de robots. Evidencia: `build/validation/control-numbers-2026-11-21/validation.json`.

## Revisión de producto,21-11-2026

Gateway `gateway-1.5.0-product` y BB-001 `bfcs-1.4.0-product` cargados con verificación de escritura y MAC comprobadas (S3 ac:a7:04:e4:14:a8, KS5002 c0:cd:d6:cb:fc:cc). Los cuatro IDs están compilados; BB-002–004 siguen pendientes de carga. Seguimiento/evasión de objetos se retiran de interfaz, parser, watchdog y capacidades. Se conservan línea/luz, seis escenas, símbolos, matriz, calibración del cabezal, administración y MIDI incorporado.

Regresiones host aprobadas: rechazo de modos retirados, seis programas de luces, nueve sonidos finitos, omisión de notas vencidas, rollover, cancelación, coexistencia con conducción y supresión de transmisiones RGB idénticas. La web comprueba activación/doble pulsación incluso con una respuesta pendiente, agrupación de100 colores, reintentos limitados de efectos, paquetes nulos/malformados, captura fallida del puntero, excepciones y saturación WebSocket, reclamación caducada y reentrada en Drive, reloj reiniciado del gateway y compatibilidad con robots antiguos. Se mantienen las suites de propiedad, protocolo, MIDI, servo, IR y firmware IDs1–4.

Chromium con gateway sintético:72 combinaciones (3 tamaños,3 idiomas,2 temas,4 pestañas), sin desbordamiento horizontal ni errores JavaScript/CSP. Mando no muestra automáticos ni escenas; Automático sí. Un contexto móvil con entrada táctil comprobó tres selecciones de color con aplicación directa y tres liberaciones de joystick, sin capturas retenidas.

Sistema físico: navegación por la web real, gesto breve de joystick y liberación, toggle de luz con velocidad20/umbral4000 en banco, toggle de escena4 estacionaria, seis animaciones nuevas, dos sonidos y tres entradas/salidas de Drive sin recargar. El gesto de25 puntos de color produjo5 órdenes. Contadores al terminar:0 timeouts ACK,0 descartes de cola y0 cortes de watchdog, sin crecimiento de uso de heap en las muestras inicial/final. El usuario confirmó «Sí, luces y sonidos». La última consulta USB muestra motores PWM0/0 y modo manual. La red anterior del portátil se restauró.

La aceptación en pista de línea/luz y la navegación de los otros robots no se verifican con estas pruebas. No hay encoders que confirmen desplazamiento físico. Evidencias y hashes: `build/validation/product-2026-11-21/validation.json`, `live.json`, `final-live.json`, `live-usb.log`, `browser-qa.log`, `touch-qa.log` y registros de compilación/carga. Capturas reales revisadas: `output/playwright/product-live-automatic-mobile.png`, `product-live-customize-mobile.png`.

## Thriller precargado, 18-11-2026

Gateway-1.4.1-thriller incorpora el archivo original del usuario en web/assets/music/thriller.mid (81087 bytes, SHA256 23dea848baac885122b49896e5caa9846fa81dc11f00dd9a8dd9b8e0f1cc660a). Se comprime a 26294 bytes dentro de WebAssets.h y se sirve desde la flash del gateway mediante /assets/music/thriller.mid. No requiere Internet ni volver a seleccionar el archivo del teléfono. El botón «Reproducir Thriller · Michael Jackson» elige el canal 4, omite su silencio inicial y usa la carga confirmada existente. Conserva el selector de los otros canales y la carga de archivos propios.

Pruebas fleet/IR-adapter, parser MIDI, sesiones, idiomas y joystick aprobadas. Se compiló y cargó exclusivamente el gateway, con MAC verificada ac:a7:04:e4:14:a8 y comprobación de escritura. No se modificó ni volvió a cargar el firmware de los robots. Tras el arranque, HTTP confirmó la versión nueva y los hashes de app, HTML, traducciones y MIDI guardado.

Chromium móvil operó la web real del gateway: Conducir BB-001, Personalizar y un toque en el botón Thriller, sin elegir archivo local. Confirmó título, canal 4, cero archivos en el input y reproducción reportada por BB-001. La pista convertida contiene 886 eventos, 242.66 segundos y primera nota de 233 Hz, sin silencio inicial. Después se probó detener música y dejar de conducir. No se enviaron comandos de ruedas. La red anterior del portátil se restauró. Captura inspeccionada: output/playwright/thriller-preset-live.png. Esta comprobación confirma la reproducción por telemetría; no añade una nueva observación auditiva del usuario.

Evidencias: build/validation/thriller-preset/fleet-tests.log, build-gateway.log, gateway-identity.log, gateway-upload.log, browser-live.log y live.json.

## Inactividad y música MIDI, 18-11-2026

Gateway-1.4.0-midi y BB-001 bfcs-1.3.0-midi cargados con verificación de escritura, tras comprobar MAC ac:a7:04:e4:14:a8 (S3, USB nativo /dev/ttyACM0) y c0:cd:d6:cb:fc:cc (KS5002, /dev/ttyUSB0). El robot conservó GPIO4 y su calibración 1995/1205/500 µs. Su registro de arranque confirma el perfil y centrado. El S3 se verificó mediante HTTP/WebSocket y recursos comparados con las fuentes; su puerto USB nativo no devolvió el registro UART del sketch durante esta captura.

Pruebas host aprobadas: expiración a 60000 ms incluso con heartbeat continuo, actividad que renueva el plazo, rollover, rechazo de la sesión vencida y nueva asignación tras la barrera STOP. La regresión de la web comprueba salida a la galería, ausencia de reconexión automática al vencer y nueva entrada sin recargar. Se mantienen las pruebas anteriores de propiedad, autenticación, joystick, sensores, servo e IR IDs1–4.

MIDI: parser probado con formatos 0/1, mapa de tempo, running status, silencios, reducción de acordes, datos truncados y límites. El reproductor local verifica tiempos, pausas, cancelación, duplicados idénticos, huecos de carga, límites y rollover. El protocolo verifica bloques de hasta 16 eventos y el STOP con despedida, que no se repite al retransmitir. El archivo del usuario «Michael Jackson - Thriller.mid» produjo 13 opciones melódicas de pista/canal. No se incluyó la canción en los recursos públicos del gateway.

En placas reales se cargaron 43 eventos del canal 12 del archivo del usuario, se confirmó reproducción y se silenció antes del ensayo de inactividad. Se mantuvieron PING a 100 ms sin ACTIVITY. La comprobación periódica observó la liberación a los 63.01 s, tras 625 PONG; el umbral exacto de 60 s está cubierto por la prueba host. Se confirmó STOP, cookie inválida, rechazo de CLAIM con la sesión vencida y asignación inmediata a un segundo dispositivo sin recarga. Cero órdenes de movimiento de ruedas. El usuario confirmó que escuchó música y despedida. La red anterior del portátil se restauró.

La prueba móvil de Chromium verificó selección del archivo, pista, carga confirmada, reproducción, retorno a la galería y ausencia de desbordamiento horizontal usando un gateway simulado con plazo acelerado de seis segundos. Esa simulación no sustituye al ensayo real de 60 segundos. Captura: output/playwright/idle-midi-mobile.png. Los cuatro robots están compilados; BB-002–004 no se cargaron.

Evidencias: build/validation/idle-midi/fleet-tests.log, ir-tests.log, ownership-ui-tests.log, build-all.log, BB-001-upload.log, gateway-upload.log, BB-001-boot.log, browser-synthetic.log y live.json.

## BB-001, centrado automático del 18-11-2026

El usuario midió izquierda 1995 µs, centro 1205 µs y derecha 500 µs con el calibrador USB. bfcs-1.2.8-home incorpora esos valores únicamente al perfil de BB-001. Los límites son extremos de pulso, no mediciones de ángulo. El barrido normal conserva ±30° nominales, calculados con la conversión del ejemplo de servo, y queda dentro de los extremos medidos. Las calibraciones provisionales antiguas de BB-001 no sustituyen este perfil.

El arranque activa el centro de 1205 µs y espera dos segundos sin bloquear el bucle. El usuario confirmó que el cabezal quedó de frente por sí solo. Este servo no devuelve su ángulo a la ESP32. La espera de centrado y los 180 ms de asentamiento posteriores son estimaciones de software, no una verificación física de llegada ni una detección de atascos.

Las lecturas ultrasónicas se invalidan durante el centrado, los movimientos, el asentamiento y las pruebas de pulso directo. Se descartan los ecos pendientes si el cabezal deja de estar estable. El gateway 1.3.2-home recibe ese estado y la web omite la distancia y el ángulo ordenado mientras la posición no está asentada. Línea y luz continúan actualizándose. Los formatos antiguos de telemetría siguen siendo aceptados.

Pruebas host e IR IDs1–4 aprobadas, con regresiones para centrado, límites medidos, NVS, rollover, ecos en tránsito y bloqueo de seguimiento antes del asentamiento. Carga y arranque verificados en BB-001 y gateway S3. La prueba real recorrió izquierda, centro, derecha y centro, con 63 muestras y todas las de cabezal inestable publicadas con distancia nula. En esta prueba final no se observaron distancias válidas nuevas; la disponibilidad de eco no queda verificada por este ensayo. No se enviaron órdenes de movimiento de ruedas. La red del portátil se restauró al terminar.

Evidencias en build/validation/BB-001-home-build.log, BB-001-home-upload.log, BB-001-home-boot.log, gateway-home-build.log, gateway-home-upload.log, gateway-home-boot.log, servo-home-ir-tests.log, servo-home-fleet-tests.log y servo-home-live.json.

## BB-001, calibración pasiva del 18-11-2026

Se cargó bfcs-1.2.5-passive en el KS5002 con MAC c0:cd:d6:cb:fc:cc, verificando escritura y arranque por USB. Esta primera etapa deja GPIO4 a nivel bajo, sin conectar el periférico PWM ni emitir el pulso de centrado de 1500 µs. CALIBRATION_HOLD se aplica a BB-001. STOP, cancelaciones y escenas tampoco habilitan el servo durante esta etapa. Los modos que necesitan orientarlo y el efecto de servo se anuncian como temporalmente no disponibles.

Las pruebas host e IR para los cuatro IDs pasaron. En BB-001 comprueban cero conexiones PWM y cero escrituras de posición durante arranque, órdenes de red, STOP y escenas. El registro real confirma «GPIO4 calibration hold: PWM disabled; physical head position unknown». El usuario confirmó que el cabezal permaneció quieto al arrancar y que mira hacia enfrente. Esa observación fija la referencia física para la siguiente etapa. El pulso correspondiente a esa referencia sigue pendiente de calibración. No se ejecutó una prueba física de giro.

Evidencias en build/validation/BB-001-passive-build.log, BB-001-passive-upload.log, BB-001-passive-boot.log, servo-passive-ir-tests.log y servo-passive-fleet-tests.log.

Fecha de actualización 2026-11-17, Asia/Shanghai. El gateway actual es el ESP32-S3-WROOM-1 con MAC ac:a7:04:e4:14:a8, flash de 16 MB y PSRAM de 8 MB. Firmware gateway-1.3.0-s3 cargado con verificación de escritura y arranque real. El gateway anterior con MAC 48:e7:29:99:50:38 corresponde a las pruebas históricas recogidas más abajo.

## Reservas y liberación en el gateway S3

LED verde GPIO4 y rojo GPIO5. Cola de telemetría de unos 49 KB en PSRAM y cola independiente para AUTH, PONG y resultados de órdenes. El arranque registra 173588 B de heap interno libre. Cada resultado de reserva incluye propietario, estado de parada y versión de propiedad. Los estados antiguos se descartan en la web. La conexión permanece abierta al volver al carrusel y un toque espera hasta dos segundos por el STOP pendiente de una reconexión. Un cierre tardío del transporte anterior no revoca el nuevo. Una pestaña sustituida recibe el código 4001 y deja de reconectar automáticamente.

Las pruebas host pasaron para treinta ciclos de asignación/liberación, parada pendiente, peticiones de sesión concurrentes, disputa de propietarios, estados atrasados y sustitución de conexiones. Las pruebas de protocolo y adaptadores de los cuatro robots también pasaron. El tiempo de pérdida de heartbeat de propietario es 1200 ms. El TTL de motor es 250 ms y el mando suspende la conducción cuando la última respuesta supera 350 ms.

En la placa real pasaron HTTP público, sesión automática, admin, bloqueo/desbloqueo, sustitución de WebSocket activo con código 4001, recuperación tras heartbeat perdido y aislamiento de callbacks del transporte anterior. Chromium cargó los cuatro robots del carrusel y los recursos locales. BB-001 estuvo online en la primera comprobación. En la comprobación final los cuatro aparecieron offline, por lo que los ciclos entre dos navegadores sobre un robot físico siguen pendientes. La conexión XJTLU del portátil se restauró y se eliminaron los perfiles de prueba.

Evidencias en build/validation/gateway-s3-build.log, gateway-s3-tests.log, gateway-s3-identity.log, gateway-s3-upload.log, gateway-s3-boot.log, gateway-s3-access-live.json y gateway-s3-live-batch.json. Las pruebas de esta revisión enviaron cero órdenes de movimiento.

## Corrección del pin del servo de BB-001

El usuario aclaró que el cabezal está conectado a GPIO4. Se corrigió RobotConfig.h a GPIO4 y se cargó bfcs-1.2.3-sensors. La escritura por hash, el arranque con Radar GPIO4 ready y el registro ONLINE en el gateway están verificados. Las pruebas host e IR para IDs1–4 pasaron. La configuración anterior en GPIO27 partió de una interpretación incorrecta del conector. La respuesta física del cabezal con esta corrección requiere confirmación en el robot.

## Diagnóstico de sensores de BB-001

En la revisión bfcs-1.2.1-sensors se configuró GPIO27 a partir de la interpretación anterior del conector. Esa interpretación se corrigió posteriormente a GPIO4. Se corrigió la telemetría del cabezal para informar el ángulo ordenado aunque el ultrasonido carezca de eco. La distancia solo es válida cuando corresponde al ángulo actual. La regresión que antes fallaba pasó para IDs1–4.

El usuario confirmó baterías y switch ON y preparó ruedas levantadas con objeto frente al sensor. La prueba real envió servo0,+25,-25,0 y modos LIGHT y LINE con LEASE, seguida de STOP y RELEASE. Se confirmó el ángulo ordenado y los modos en telemetría. La red anterior del portátil se restauró. El eco ultrasónico siguió ausente y las entradas de línea se mantuvieron0/0. La respuesta mecánica del servo y las ruedas requiere observación del usuario. Se solicitó foto del extremo del cable en el módulo ultrasónico. Esta investigación permanece abierta. Evidencia en BB-001-sensors-diagnostic.json, BB-001-functions-real.json y sensors-fleet-tests.log, dentro de build/validation/.

## Carga del KS5002 BB-001

ESP32-D0WD-V3 rev3.1 en el adaptador CP210x003/006, puerto /dev/ttyUSB0 y MACc0:cd:d6:cb:fc:cc. Compilado con BFCS_ENABLE_WIFI1 y ROBOT_ID1. Escritura verificada por hash. Arranque real confirmado como BB-001, perfil KS5002-v1 y firmware bfcs-1.2.0-functions. El registro informa matriz HT16K33 en0x70, servo GPIO4 y símbolo NVS restaurado. Registro real en el gateway confirmado como ONLINE, controlable y STOP, con ACK29 ms en esta muestra. Anuncia seis rutinas, cuatro modos y once efectos. Se observaron dos estaciones físicas, robot y portátil. La conexión anterior del portátil se restauró. Movimiento y calibración física de sensores pendientes. Evidencia de red en build/validation/BB-001-network.json. Evidencia en build/validation/BB-001-identity.log, BB-001-upload.log y BB-001-boot.log.

## Sesiones automáticas y tarjetas con fotografía

Revisión actual del17-11-2026. Cada navegador recibe una cookie de sesión propia al abrir la página. Conducir reclama exclusivamente el robot antes de abrir el mando. Ocupado y Sin conexión impiden acceder a esa pantalla, incluidos enlaces directos. El propietario puede dejar de conducir. Cerrar, pasar a segundo plano o perder heartbeat libera su robot con barrera STOP. Admin mantiene acceso por usuario y contraseña, supervisión y bloqueo dinámico por dispositivo.

Las tarjetas usan la fotografía real proporcionada, aumentan su altura y se centran al redimensionar. Los logos transparentes suministrados alternan azul marino en claro y blanco en oscuro. El tema oscuro diferencia fondo y tarjetas. El mando muestra las seis escenas y cuatro símbolos directamente. Todos los recursos, incluido el QR de acceso, residen en flash.

- Host y regresión IR IDs1–4 aprobados. Incluyen disputa por propiedad, release del propietario, cierre de socket, heartbeat vencido, bloqueo/desbloqueo, tokens distintos, tickets de un uso, slot reservado para admin, reconexión con la misma cookie tras heartbeat vencido, cierre tardío del socket anterior y watchdog de motores.
- Chromium con cinco navegadores independientes y robots sintéticos aprobado. Un ganador en reclamación simultánea, cuatro ocupados y quinto visitante bloqueado, cierre y nueva asignación, protección de enlaces, seis escenas, cuatro símbolos, cuatro modos y efectos. Veinticuatro combinaciones de idioma, tema y tamaño sin desbordamiento horizontal. Evidencia en `build/validation/visitors-multiclient.log`.
- Gateway48:e7:29:99:50:38 identificado antes de cargar. Escritura verificada por hash. Ocho recursos HTTP cotejados byte a byte con las fuentes. Acceso automático, cookies independientes, admin, logout, bloqueo/desbloqueo y tráfico HTTP/WebSocket comprobados en el AP abierto. Doce combinaciones de idioma, tema y tamaño comprobadas en la placa.
- La prueba real detectó y permitió corregir la duración del buffer de Set-Cookie requerido por HTTPD. El verificador comprueba que una cookie admin conserva ese rol al recuperar su sesión y que el mismo visitante conserva su identidad. También mantiene un socket antiguo abierto sin heartbeat, recupera la sesión con la misma cookie y confirma que cerrar después el socket viejo conserva la conexión nueva.
- QR SVG decodificado con zxing-cpp. Destino `http://192.168.4.1/`. El teléfono debe estar asociado a BeetleBot-Fleet.
- Los cuatro binarios de robot están compilados con ID individual. BB-001 ya está cargado y su arranque está verificado. Las cargas de BB-002–004 y la aceptación física permanecen pendientes. En el gateway había cero robots online. Se enviaron cero órdenes a motores físicos. Las pruebas de cinco navegadores no constituyen cinco estaciones Wi-Fi físicas. La conexión previa del portátil se restauró.

Evidencia actual en `build/validation/manifest.json`, `visitors-upload.log`, `visitors-tests.log`, `visitors-ir-tests.log`, `visitors-network-final-live.json`, `visitors-access-final-live.json` y `visitors-browser-final-live.log`.

## Historial de revisiones anteriores

## Integración de funciones del17-11-2026

El gateway48:e7:29:99:50:38 recibió la integración final de navegación y funciones. Se volvió a identificar la MAC, se comprobó el hash de escritura y se verificó la aplicación desde el AP abierto. Las fuentes incrustadas coinciden con los cinco recursos HTTP obtenidos del gateway.

La vista pública muestra el carrusel y Navegar. La pantalla dedicada ofrece Mando, Automático, Personalizar y Sensores. Las pruebas reales de Chromium verificaron navegación y regreso, cuatro pestañas, controles de invitado deshabilitados y doce combinaciones de idioma/tema/tamaño con cero errores durante la comprobación. Las pruebas reales HTTP/WebSocket de autenticación, roles y bloqueo/desbloqueo también pasaron. Login HTTP admin264 ms y operador52 ms. Se restauró la red anterior del portátil.

En la comprobación había cuatro registros configurados y cero robots online. La prueba de modos y actuadores se realizó con periféricos/robots simulados. No se enviaron órdenes a motores físicos. Los cuatro binarios `bfcs-1.2.0-functions` están compilados con ID/perfil individual y pendientes de carga.

Las pruebas host pasaron para la tabla de línea, histéresis de luz, rangos de seguimiento de objeto, captura de eco por interrupción, timeout sin avance, exploración lateral acotada, buzzer, servo y símbolos. MODE exige renovación LEASE. EFFECT no extiende la vigencia de motores. Los cuatro adaptadores reales del sketch verifican modo firmado, efecto simultáneo, expiración, OK IR y tamaño de telemetría. La regresión IR IDs1–4 pasó.

La prueba de navegador con datos sintéticos cubrió cuatro modos, once efectos, seis rutinas, lectura de sensores, bitmap8×8, teclado dentro del editor, STOP/LOCK al volver, reserva conservada, enlace directo tras recarga y admin. Se conservaron las bibliotecas verificadas del proyecto después de revisar los ZIP del usuario. Se documentó el mapa común de las guías oficiales KS5002/KE3059 y la adaptación de los ejemplos Nano en [FEATURES.md](FEATURES.md).

La aceptación física de los cuatro robots, umbrales, motores, cabeza, pantalla, RGB y sonido sigue pendiente, junto con nueve estaciones y duración. Los límites nominales del servo existentes se mantienen entre45° y135°.

La evidencia actual figura en `build/validation/manifest.json`, `functions-*.log/json` y capturas `functions-*-live.png`. Las capturas terminadas en `synthetic` contienen datos simulados.

## Revisión de mando HCI y reservas

La revisión del mando se cargó en el gateway48:e7:29:99:50:38 con hash verificado y arranque `auth=OPEN` comprobado. Un portátil real se asoció sin contraseña: los cinco assets HTTP coinciden con las fuentes y Chromium verificó12 combinaciones de idioma/tema/tamaño, selector y vista mínima sin errores. Suite real HTTP/WebSocket de acceso y roles: PASS; conexión anterior restaurada. Capturas reales `remote-public-es-light-live.png` y `remote-public-zh-dark-mobile-live.png`. Los cuatro robots nuevos están compilados, **sin cargar ni prueba física de joystick**. Evidencia `remote-*.log/json` y manifiesto actual; los informes de despliegue previos se conservan por separado.



Cambios solicitados: vista pública/operador con selector de tarjetas superpuestas, swipe y mando físico simplificado; joystick proporcional en lugar de flechas visibles; I/O/T con etiquetas Saludar/Girar/Bailar; bloquear/desbloquear mando, reserva hasta release administrativo y loader XJTLU/robot. El dashboard completo de admin se conserva. Idiomas y temas se mantienen.

Software: pruebas portables PASS para reserva por usuario independiente del slot de sesión, bloqueo/desbloqueo, rechazo de release desde operador, reserva al desconectar/caducar/reiniciar sesión y restauración bloqueada de snapshots válidos. Se rechazan snapshots con usuario fuera de rango o duplicado. Guardado NVS fuera del mutex/router cada50 ms y solo por cambios de propietario. La restauración de NVS tras corte físico de alimentación todavía no se ha ensayado.

Joystick: PASS para zona muerta12%, velocidad radial monótona, límites ±160 por rueda, recta, retroceso, pivote y curva. DRIVE se valida por tipo/rango, se firma HMAC y conserva TTL/watchdog/secuencias. Los cuatro adaptadores compilados ejecutan esfuerzos desiguales, reversa y rueda a cero con polaridad DRV8833 correcta; cero esfuerzo usa DIR LOW/PWM0. DRIVE caducado detiene. IR IDs1–4 sigue PASS. El firmware nuevo anuncia differential=true; el gateway rechaza DRIVE para versiones anteriores.

Chromium con **robots sintéticos**, no motores reales: PASS para swipe, selección por tarjeta/flechas/indicadores, disparador radial lento/rápido, curva con ruedas desiguales, STOP al soltar/cancelar/perder captura/foco/cambiar idioma, bloqueo/desbloqueo, reserva tras salir, otro operador rechazado y release admin. Admin conserva resumen, tablas, sesiones, acceso, métricas y eventos.12 combinaciones de idioma/tema/tamaño sin overflow, PNG original cargado, loader visible durante espera y cero errores JavaScript. Capturas con sufijo `synthetic` y logs `remote-browser-synthetic.log` / `remote-visual-synthetic.log`.

La aceptación con ruedas/suelo, sensibilidad, velocidad mínima útil, curvas, reserva NVS tras apagado y cuatro teléfonos permanece pendiente. No se enviaron órdenes a motores físicos durante las pruebas de interfaz.

## Carga y comprobación real del AP abierto

El usuario pidió cargar la revisión preparada. Se volvió a identificar `/dev/ttyUSB0`: ESP32-D0WD-V3 rev3.1, MAC48:e7:29:99:50:38, coincidente con el gateway central. Carga con `--verify`: PASS, hash de escritura verificado. Arranque UART: PASS, DHCP .100–.110, canal6, `auth=OPEN`, max_connection10 y servidor listo. Recursos de arranque: heap129420 B, mínimo129360 B, pila router6012 B.

Asociación real del portátil **sin suministrar contraseña Wi-Fi**: PASS. HTML, CSS, JavaScript, catálogo de traducciones y PNG obtenidos desde `192.168.4.1` coinciden byte a byte con sus fuentes (tras descomprimir gzip cuando corresponde). Prueba real HTTP/WebSocket de login admin/operador, dashboard público, autorización, bloqueo/desbloqueo y rechazo de contraseña incorrecta: PASS. Cero órdenes de motor. Se restauró la conexión anterior del portátil y se eliminó el perfil temporal de prueba.

Evidencia: `build/validation/open-ap-upload.log`, `open-ap-boot.log`, `open-ap-network-live.json`, `open-ap-access-live.json` y manifiesto actualizado. Esta comprobación confirma un cliente real; no acredita nueve estaciones, motores ni duración. Los cuatro robots continúan sin cargar en esta sesión.

## Preparación anterior sin placa: AP abierto, tres idiomas y dos temas

El usuario desconectó la ESP32 y solicitó continuar sin ella. La carga inmediatamente anterior de la interfaz multilingüe terminó: `/tmp/bfcs-i18n-upload.log` contiene escritura completa, verificación de hash y reinicio. **En ese momento la revisión posterior con AP abierto no se había cargado ni arrancado.** Compilación final PASS: gateway y cuatro robots; tamaños en [BUILD_SIZES.md](BUILD_SIZES.md). Durante esa preparación no se conectó ninguna placa; la carga y comprobación posterior se documentan arriba. Las mediciones físicas históricas que siguen corresponden a revisiones anteriores.

- Red actual: `BeetleBot-Fleet`, `wifi_security=open`, contraseña Wi-Fi vacía. Gateway solicita `WIFI_AUTH_OPEN` y verifica lectura de modo, contraseña vacía, IP y diez asociaciones configuradas. Los robots llaman a WiFi.begin sin contraseña. Se conservaron hash/sal admin, cuentas, claves HMAC, perfiles, ID, direccionamiento y watchdogs. Hay que actualizar gateway y los cuatro robots.
- UI: español, inglés y chino simplificado; tema claro/oscuro, preferencias locales, valores iniciales según navegador/sistema. El PNG original XJTLU de1080×230 se sirve sin modificar desde la flash. CSS, JavaScript, traducciones y logo son locales.
- Pruebas host: PASS para núcleo, protocolo HMAC, adaptador de robots IDs1–4, conexión sin contraseña e IP fija por ID, acceso público, operador sin contraseña, errores/login timeout, catálogo de traducciones y persistencia. Provisionado: PASS para nuevos AP abiertos, compatibilidad de configuraciones WPA2 antiguas y rechazo de modo/contraseña contradictorios.
- Chromium contra **fixture sintético**, no ESP32: PASS en12 combinaciones (3 idiomas ×2 temas × escritorio1440/móvil390), logo cargado, preferencias tras recarga, traducción de errores y formulario conservado; cero errores JavaScript. El401 esperado de una contraseña de prueba incorrecta sigue visible como respuesta HTTP en consola.
- Control **simulado**: cambiar de idioma durante una pulsación envía STOP, conserva sesión y propiedad y mantiene sin traducir los códigos MOVE/FORWARD del protocolo. Acceso admin, eventos en chino y móvil sin overflow: PASS. No hubo órdenes a motores físicos.
- Evidencia: `build/validation/i18n-browser-synthetic.log`, `i18n-control-synthetic.log`, `open-ap-tests.log`, manifiesto actual y capturas `output/playwright/locale-*-synthetic.png` / `admin-zh-dark-mobile-synthetic.png`. Las cifras de robots/estaciones de esas capturas son datos sintéticos rotulados.

Pendiente después de la comprobación del gateway: asociación de móviles, cuatro robots cargados y registrados, cambio visual de idiomas/temas desde la placa, parada física, nueve estaciones y prueba de duración. Compilar y verificar en simulación no sustituyen estas pruebas.

## Revisión anterior desplegada: acceso público y login ligero

Solicitud del usuario: dashboard visible sin cuenta, operadores sin contraseña con bloqueo/desbloqueo administrativo y estilo Carbon/Apple. La comprobación anterior de27992 ms procede del registro serie compartido por el usuario. Esa revisión anterior está **cargada y verificada por hash** en el gateway48:e7:29:99:50:38.

Mediciones directas de esta revisión (`access-auth-serial.log` / `access-live.json`):

| Operación | ESP32 (registro serie) | HTTP desde portátil |
|---|---:|---:|
| Login admin, PBKDF2-SHA2561000 | 275 ms | 297 ms |
| Login operator01 sin contraseña | 22 ms | 46 ms |
| Nueva entrada del operador tras desbloqueo | 6 ms | Verificación200 OK |

Prueba real HTTP/WebSocket: PASS para dashboard público200, cuatro registros configurados, ausencia de sesiones/tokens/eventos privados en respuesta pública, rechazo de primera trama de control sin autorización, login admin, login operador sin contraseña, PING/PONG/FLEET de ambos roles, rechazo de gestión de acceso desde operador, bloqueo que invalida cookie/sesión/WebSocket, consulta pública aun bloqueado, desbloqueo/nueva sesión y rechazo de contraseña admin incorrecta. Se enviaron **cero órdenes de motor**. Se restauró la conexión Wi-Fi anterior del portátil.

El test detectó una diferencia de comportamiento del SDK5.5.5 en el upgrade WebSocket. Se corrigió mediante AUTH inicial con ticket aleatorio de un uso y5 s de vigencia, obtenido por `/api/me` con cookie válida. Las pruebas del núcleo cubren reutilización, vencimiento, bloqueo de operador y rollover de tickets. Un transporte WS sin AUTH no recibe telemetría privada ni permite acciones.

Regresión IR y adaptador de red IDs1–4: PASS. Migración de configuración: PASS; conserva PSK/claves HMAC y elimina contraseñas de operador. El core invalida sesión, propiedad y tickets al bloquear, con barrera STOP. La prueba física de esa parada con motores sigue pendiente, igual que las nueve estaciones/30 minutos del informe original.

Revisión visual en Chromium: vista pública1440×1100, operador sin contraseña, perfil bloqueado no seleccionable, asignación y hold/release; admin con contraseña, toggles de acceso y móvil390×844 sin overflow. Capturas `public-carbon-desktop-synthetic.png` y `admin-carbon-mobile-synthetic.png` usan **datos sintéticos rotulados**; sus cifras de estación/heap/ACK no son mediciones del gateway.

Además se verificó **Chromium contra el gateway real**, conectado a su AP sin acceso a Internet: vista pública sin login, controles de invitado deshabilitados, login admin hasta UI+WebSocket listo en1111 ms en la pasada final (incluye render; una pasada anterior registró568 ms), entrada de operador sin contraseña y móvil390×844 sin overflow. Consola sin errores ni warnings. Capturas reales: `output/playwright/public-carbon-live.png`, `admin-carbon-live.png` y `operator-carbon-mobile-live.png`; no muestran robots registrados. Evidencia `build/validation/public-access-real-browser.json`. La red anterior del portátil se restauró al finalizar.

Compilación actual:996208 B flash,71344 B RAM global; assets gzip14537 B. No se ha cargado ningún robot en esta revisión. Los tamaños y mediciones anteriores de este documento son históricos.

## Verificación real del gateway

- Respaldo previo: `build/gateway-backup/before-bfcs-48e729995038.bin` (4194304 B), checksum SHA256 guardado junto al archivo.
- Carga: `arduino-cli upload ... --input-dir build/gateway --verify`; hash verificado; registro en `build/validation/gateway-upload.log`.
- Reinicio y captura de10 s por UART: `build/validation/gateway-boot.log`. DHCP leído `.100..110`, SDK8 slots; AP leído max_connection10, canal6, WPA2, IDF5.5.5; servidor HTTP/WS y router UDP inicializados sin error.
- Escaneo desde el portátil: SSID `BeetleBot-Fleet`, BSSID48:e7:29:99:50:39, canal6, WPA2, señal100 en ese escaneo. Esto demuestra emisión del AP, no asociación de nueve clientes.
- Recursos medidos al boot, **0 estaciones / sin carga**: heap131064 B, mínimo130988 B, mínimo stack libre de la tarea loop6012 B. Son medidas reales de ese arranque, no resultados de30 min ni de multiusuario.
- LEDs externos y clientes del panel en la Wi-Fi real todavía no verificados.

## Evidencia ejecutada

1. `bash tests/run_tests.sh`: PASS. Regresión del sketch IR original para IDs1–4, seis escenas, símbolos/NVS simulado, selección/broadcast, filtro IR, giro suave y fallos PWM, servo y rollover.
2. `bash tests/run_fleet_tests.sh`: PASS. Núcleo real `FleetCore`: carrera de asignación serializada, exclusión, rechazo de otro propietario, desconexión/generación de socket, barrera STOP, expiración y rollover. `MotorWatchdog`: TTL, secuencias, STOP anterior a movimiento retrasado, duplicados sin renovar, exceso de velocidad, rutina/lease y no resurrección.
3. Protocolo real `WireProtocol`: PASS. HMAC contrastado con Python hashlib/hmac, manipulación de bytes, clave errónea, truncamiento, versión incorrecta y validación estricta de números/direcciones/TTL. Crypto host usa libmbedcrypto; compilación ESP32 usa mbedTLS del SDK.
4. Adaptador real `RobotFleetClient` y sketch con `BFCS_ENABLE_WIFI=1`: PASS para IDs1–4, bajo periféricos/Wi-Fi/UDP/NVS simulados. Registro firmado, dirección inversa DRV8833, bloqueo de órdenes IR durante permiso Wi-Fi, escenas1–3, caducidad, OK IR, rechazo de repetición/identidad/epoch incorrectos y pérdida de radio.
5. Compilación Arduino: gateway y cuatro robots, core3.3.12/IDF5.5.5. Detalle de la revisión final en `build/validation/compile.log`. Advertencia conocida de IRremote: no existe LED_BUILTIN y se desactiva su realimentación LED; no afecta al pin IR19 ni a los LEDs externos del gateway.
6. Navegador Chromium real con servidor loopback **sintético**, `tests/mock_gateway.py`: login admin/operador; rol operador oculta administración; movimiento mantenido y STOP al soltar; rutina/SPIN y STOP; pérdida de foco y liberación deshabilitan control. Vistas1440×1100 y390×844, sin desbordamiento horizontal; capturas revisadas visualmente en `output/playwright/`. Los valores9 estaciones/heap/ACK de esas capturas son datos ficticios del fixture, **no mediciones ESP32**. Este servidor no prueba autorización del firmware: esas políticas se revisaron en código/núcleo por separado.

## Recursos de compilación

Los tamaños finales se recogen del compilador, no de un sistema encendido. Ver `build/validation/compile.log` y `BUILD_SIZES.md`. El flash disponible por app es1310720 bytes. La memoria global del gateway es66952 bytes y la de cada robot50808 bytes; el heap en ejecución será menor por Wi-Fi, tareas, colas y clientes HTTP.

Web embebida comprimida: index2712 B + CSS3366 B + JS5558 B =11636 B. Ningún asset requiere Internet. La prueba real con Internet desconectado todavía falta.

## Matriz de aceptación física

| Test | Criterio | Estado | Evidencia que falta |
|---|---|---|---|
| 1 | Gateway crea AP | PASS | Boot UART y SSID/WPA2/canal6 detectado; .1 y max_connection10 leídos |
| 2 | LEDs físicos correctos | Pendiente | Cableado, polaridad y estados listos/fallo/degradado |
| 3 | Cuatro IDs registrados | Pendiente | MAC/kit/ID real, registro y ACK STOP de cuatro unidades |
| 4 | 4 robots + 4 teléfonos + PC | Pendiente | 9 MAC distintas asociadas y leases/IP sin conflicto |
| 5 | Nueve estaciones durante30 min | Pendiente | Exportación continua + observación de los nueve dispositivos |
| 6 | Cuatro controles simultáneos | Pendiente | Un teléfono/cuenta/robot distinto, ruedas y dirección correctas |
| 7 | Dos operadores no obtienen el mismo robot | Host PASS; físico pendiente | Intentos simultáneos desde dos teléfonos; ROBOT_ALREADY_ASSIGNED |
| 8 | No puede mover el robot de otro | Núcleo PASS; sistema físico pendiente | Intento WS manual autorizado con cuenta no propietaria; cero movimiento |
| 9 | Desconectar teléfono detiene≤500 ms | Simulación PASS; medida pendiente | Medida de orden de parada/PWM con reloj o vídeo calibrado; registrar incertidumbre |
| 10 | STOP ALL detiene cuatro | Código revisado; físico pendiente | Cuatro salidas paradas, cuatro propietarios liberados; no reanudación automática |
| 11 | Tres rutinas desde web | Adaptador PASS; físico pendiente | GREETING, SPIN, DANCE y cancelación en cada robot |
| 12 | Sin Internet | PASS en portátil real | Dashboard/login/admin/operador funcionan en AP sin Internet; teléfonos/multiusuario pendientes |
| 13 | Reconexión segura | Secuencias/epoch/STOP implementados; físico pendiente | Apagar/reencender cada nodo; nuevo registro y STOP antes de reclamar |
| 14 | Inválidos/replay/sesión vencida | Núcleo/protocolo PASS; sistema físico pendiente | Inyección en gateway encendido, expiración30 min, cero actuación |

## Campaña de medición

| Magnitud | Instrumentación preparada | Resultado físico actual |
|---|---|---|
| Latencia de comando | ACK RTT gateway↔robot; no equivale a rueda física | No medida |
| Latencia WebSocket | PING/PONG con performance.now en cada navegador | No medida en gateway real |
| Pérdida UDP | Contadores RX/huecos/errores/reintentos; capturar paquetes enviados/recibidos para pérdida exacta | No medida; huecos no equivalen a pérdida exacta |
| Reconexión | Registrar corte de alimentación y primer ONLINE/control confirmado en el mismo reloj de observación | No medida |
| Heap libre/mínimo | ESP.getFreeHeap/getMinFreeHeap en gateway y nodos | Gateway al boot:131064/130988 B; carga y robots pendientes |
| Stack libre mínimo | uxTaskGetStackHighWaterMark en bytes (port ESP-IDF) | Gateway loop al boot:6012 B; bajo carga pendiente |
| Estaciones Wi-Fi | WiFi.softAPgetStationNum + inventario MAC físico | 0 en arranque real; nueve pendientes |
| Jitter del loop | Máximo de micros() observado en el router | No medido |

En el PC admin, iniciar «Registrar mediciones», anotar hora/dispositivos/canal/batería, mantener los nueve equipos durante30 minutos y descargar JSON antes de cerrar. La sesión caduca a30 minutos; el registro debe incluir esa expiración y una nueva entrada para completar el periodo observado si hace falta. La campaña no debe deshabilitar el timeout de seguridad para conservar una sesión.

Registrar cortes de teléfono durante movimiento y rutina, pérdida/reordenación UDP controlada, competencia por propiedad y STOP ALL. Ejecutar primero con ruedas elevadas. Para estimar latencia de parada con vídeo, mostrar la acción de desconexión y las ruedas/salida de motor en la misma toma y registrar fps/error; medir la desactivación PWM con instrumentación cuando se requiera verificar el límite del controlador, pues inercia de ruedas y retirada de potencia no son lo mismo.

Criterio de cierre: completar las14 filas con evidencia real, adjuntar mediciones y confirmar pines/movimiento en cada kit. Hasta entonces no declarar listo para exposición ni verificado para nueve clientes.

## Incidencia posterior: login (2026-11-16)

El usuario indicó401 en consola, sin mensaje en pantalla y botón Entrar deshabilitado. Prueba real desde el portátil en el AP: `/api/me` respondió401/AUTH_REQUIRED en746 ms (consulta inicial sin cookie); `POST /api/login` con las credenciales showcase quedó sin respuesta hasta el timeout de20 s del cliente. La conexión XJTLU se restauró automáticamente al terminar. Evidencia: `build/validation/login-before-fix.json`. No se atribuye todavía la espera a una causa confirmada.

Revisión preparada: `/api/me` retorna200 con authenticated=false cuando no existe sesión; login/operaciones protegidas mantienen validación. El navegador limita espera, muestra error y habilita otra vez el botón. La tarea PBKDF2 pasa a prioridad idle para dejar ejecutar IDLE0 sin bajar las120000 iteraciones ni desactivar el watchdog; se añaden mensajes de duración/resultado sin credenciales al registro serie.

Regresión del script web real con DOM/HTTP simulados: PASS para consulta sin sesión, timeout, credenciales incorrectas, JSON inválido y recuperación del botón. Todas las pruebas de flota siguen pasando. Gateway recompilado:991700 B de flash,66952 B de RAM global. La corrección **todavía no está cargada ni validada en el gateway**: el CP2102 volvió a fallar con errores USB-71/-62, el reinicio USB tampoco recuperó el enlace y el dispositivo dejó de enumerarse. El hash/carga de la revisión anterior permanece como último despliegue confirmado.

La incidencia «corrección todavía no cargada» de la sección histórica anterior quedó sustituida por esta revisión actual y su validación real de acceso.
