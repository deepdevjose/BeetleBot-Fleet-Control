#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/bfcs/FEATURES.md"
# Funciones y correspondencia de hardware

Fuentes oficiales contrastadas el16-11-2026:
- KS5002: https://docs.keyestudio.com/projects/KS5002/en/latest/docs/Arduino_C%20Tutorial/Arduino_C_Tutorial.html
- KE3059: https://www.keyesrobot.cn/projects/KE3059/zh-cn/latest/docs/Arduino%E6%95%99%E7%A8%8B.html
- Fuente oficial KE3059: https://github.com/keyeswiki/KE3059-Keyes-Beetlebot-ESP32-3-1-/blob/master/docs/Arduino%E6%95%99%E7%A8%8B.md

Ambas guías ESP32 publican el mismo mapa: motores33/26 y32/25, ultrasonido Trig5/Echo18, línea17/16 (negro1), luz34/35 (más luz aumenta lectura), servo4, RGB14, buzzer2 y matriz21/22. Las carpetas locales Arduino Code contienen ejemplos Nano (motores4/6 y2/5, servo9, ultrasonido8/7 y luzA6/A7). Se adaptan sus funciones y se usa el mapa ESP32 oficial, conservando los originales.

Cobertura de proyectos de la guía: RGB y efectos; buzzer/tonos/melodía; matriz8×8 con símbolos y editor; servo limitado a45–135°; conducción y velocidad; distancia ultrasónica y lecturas de sensores; línea y luz (seguimiento y evasión de objetos retirados); IR existente; Wi-Fi STA en robots/AP en gateway; comunicación de comandos y control multifunción desde la web. Los ejemplos STA/AP/AP+STA y la app móvil de fábrica son ejercicios de transporte: BFCS conserva su gateway/AP único y sus roles, sin sustituirlos por servidores independientes en cada robot. Fútbol/catapulta/grúa requieren montaje adicional y no están en la página de proyectos solicitada; no se asumen accesorios instalados.

La validación física y calibración de umbrales, sensores y giro en cada unidad permanecen pendientes. Los límites mecánicos del servo existentes se conservan.

## Acceso desde la web

El carrusel muestra tarjetas altas con la fotografía real y el botón «Conducir». Cada navegador obtiene una sesión automática. Conducir reclama la unidad y espera confirmación antes de abrir `#control/BB-00N`. Las unidades ocupadas o sin comunicación impiden acceder al mando. «Dejar de conducir», volver, cerrar o desconectar libera la asignación y solicita STOP. El mando muestra los movimientos numerados1–6; los símbolos I/O/T/corazón están en Personalizar.

La pantalla de control ofrece Mando, Automático, Personalizar y Sensores. Cada pestaña tiene su propio contenido tanto en móvil como en escritorio. Mando muestra conducción y los movimientos numerados1–6; Automático reúne solo línea y luz; Personalizar contiene luces, sonidos, música, símbolos y editor. El botón Detener permanece visible al desplazar la pantalla. Las funciones se habilitan solo con sesión de propietario, red reciente, confirmación de STOP y capacidad anunciada por el robot. Admin conserva su vista completa.

## Matriz de cobertura

| Proyectos KS5002 / KE3059 | Integración BFCS | Estado de software |
|---|---|---|
| 01 RGB | Color, arcoíris, secuencia, parpadeo y apagado | Implementado y probado en host/UI |
| 02 Buzzer | Siete notas, escala/melodía y silencio; tonos acotados | Implementado y probado en host/UI |
| 03 Matriz | I/O/T/corazón, editor8×8 y brillo0–15 | Implementado y probado en host/UI |
| 04 Servo | Cabeza45–135° nominales, centrado y transición suave | Implementado; se conservan los límites existentes |
| 05 Motores | Joystick diferencial, velocidad proporcional y STOP | Implementado y probado con periféricos simulados |
| 06 Ultrasonido | Captura por interrupción; sin pulseIn ni espera larga | Eco/timeout probados en host |
| 07 Seguir objeto | Retirado de UI, gateway y firmware | Las órdenes antiguas se rechazan |
| 08 Evitar obstáculos | Retirado de UI, gateway y firmware | Las órdenes antiguas se rechazan |
| 09–10 Línea | 11 avance,10 arco izquierdo,01 arco derecho;00 recupera la última corrección hasta300ms y para | Probado en host IDs1–4; falta aceptación física |
| 11–12 Luz | Lectura ADC1 de ambos sensores, umbral ajustable e histéresis | Implementado y probado en host |
| 13–14 IR | Selección, manual, OK, seis escenas y símbolos conservados; código recibido visible | Regresión IR IDs1–4 PASS |
| 15–18 Wi-Fi/comandos | Robots STA, gateway AP abierto y protocolo BFCS autenticado | Transporte integrado; no sustituye la red por demos aisladas |
| 19 Matriz vía Wi-Fi | Editor y comando firmado de ocho filas hexadecimales | Implementado y probado en UI/parser |
| 20 Multifunción | Toda la pantalla de control integrada por propietario | Implementado; validación de hardware pendiente |

## Ejecución y seguridad

Firmware de robot `bfcs-1.4.0-product`: anuncia seis rutinas (`routines=63`), dos modos (`modes=9`, LINE/LIGHT con sus bits originales) y dieciséis tipos de efectos (`effects=65535` con todo el hardware listo). Si falla el PWM del servo se oculta el efecto de mover la cabeza; línea y luz siguen disponibles. Si el buzzer no inicia, se omiten los efectos de audio. Los firmwares anteriores siguen registrándose; sus capacidades nuevas quedan deshabilitadas en UI y gateway.

MODE se renueva desde el navegador mediante LEASE cada100 ms, con TTL250 ms y watchdog local. Cambiar a Sensores/Personalizar conserva el modo mientras la página siga visible; Detener, salir, perder foco/conexión o volver al carrusel lo detiene. EFFECT avanza la protección de secuencia pero **no extiende el permiso de motores**. Los efectos RGB pueden coexistir con conducción manual; mover la cabeza termina un modo automático. Una escena nueva interrumpe el modo anterior. El OK IR sigue disponible como parada local.

Los límites de los ejemplos se adaptaron al controlador existente: esfuerzo máximo160, vueltas suaves y servo con los límites previos. No se copiaron los delay largos ni pulseIn sin timeout de los ejemplos de fábrica. El ultrasonido tarda hasta25 ms en declarar ausencia de eco, pero el loop no espera ese tiempo. El umbral inicial de luz3000 proviene de la guía, con histéresis80; se debe ajustar con las lecturas de cada unidad.

### Revisión de producto del21-11-2026

Seguimiento/evasión de objetos se retiraron por decisión del usuario. Sus IDs numéricos quedan reservados para no desplazar LINE/LIGHT; no se anuncian ni se aceptan como MODE. El ultrasonido sigue visible como lectura en Sensores y conserva captura por interrupción, edad real y descarte durante movimiento del cabezal.

Los modos de línea/luz y las seis escenas son botones de activación: otra pulsación detiene. Cambiar al mando termina el automático; consultar Sensores/Personalizar conserva el modo. Las activaciones esperan confirmación de telemetría y caducan si no llega, sin reactivar órdenes canceladas. Drive recupera su estado al fallar o caducar una reclamación. El envío captura excepciones y exceso de cola WebSocket; la pérdida de captura del puntero libera el joystick. Se mantienen TTL, watchdog, propiedad exclusiva, bloqueo, parada IR y caducidad por inactividad.

La rueda de color funciona con ratón, tacto y teclado, con intensidad y siete muestras rápidas; elegir aplica sin botón adicional. Los valores pendientes se sustituyen por el más reciente y se envía un solo efecto importante a la vez, con reintentos limitados ante ROUTING_FAILED. Los programas se ejecutan localmente, no por secuencias enviadas desde el navegador: arcoíris, secuencia, parpadeo, respiración, cometa, patrulla, fuego, destellos y aurora. Hay nueve sonidos cortos, además de notas, melodía y el MIDI incorporado. STOP cancela reproducción y colas pendientes.

La tira RGB no vuelve a transmitir fotogramas idénticos. Los sonidos son finitos, interrumpibles y omiten notas vencidas tras una pausa del loop. Los efectos auxiliares no renuevan el permiso de motores.

## Bibliotecas

Se revisaron los ZIP originales sin modificarlos: Adafruit NeoPixel1.12.4, ESP32Servo3.0.6, IRremote4.4.1 y HT16K33 de Keyestudio. La integración conserva las bibliotecas ya verificadas con el proyecto (NeoPixel1.15.5, IRremote4.7.1 y HT16K33 de Keyestudio) y el servo LEDC existente. No instancia otro controlador PWM que compita por canales de motores/buzzer. No se añaden dependencias externas al dashboard.

## Validación pendiente

Los ensayos de host y navegador usan periféricos/robots simulados. Falta cargar cada robot con su ID correcto, comprobar conexiones reales, altura/polaridad del sensor de línea, umbral de luz, alcance de eco y giro en el suelo. El sensor de línea detecta negro o ausencia de superficie como1; este modo no incorpora detección de bordes. Faltan aceptación de matriz/servo/sonido/RGB físicos y nueve estaciones/soak. No se ejecutaron órdenes a motores reales como parte de las pruebas UI.
