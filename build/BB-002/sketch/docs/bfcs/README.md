#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/bfcs/README.md"
# BeetleBot Fleet Control System

Gateway local ESP32 y cuatro robots, con panel web para administrador y operadores. Estado actual: gateway con AP abierto, galería de robots, pantalla dedicada con joystick y funciones de robot, tres idiomas, dos temas y logo XJTLU cargado y verificado por hash. Arranque, asociación Wi-Fi sin clave, recursos web y acceso HTTP/WebSocket comprobados en la placa real. Los cuatro firmwares nuevos de robot están compilados. BB-001 KS5002 está cargado, su arranque está verificado y su registro ONLINE en el gateway está confirmado. Las cargas de BB-002–004 y la conducción física con joystick y modos automáticos siguen pendientes. Consulte el [informe de pruebas](TEST_REPORT.md) antes de utilizarlo en una exposición.

Revisión21-11-2026: gateway `gateway-1.5.0-product` y BB-001 `bfcs-1.4.0-product`. Se retiran seguimiento/evasión de objetos; Mando contiene conducción y los movimientos1–6; Automático reúne solo línea/luz. Los movimientos y modos conservan doble pulsación para detener. Personalizar incorpora rueda de color con aplicación directa, seis animaciones adicionales y nueve sonidos. Se comprueban excepciones de socket, captura del puntero, colas de efectos, reentrada de Drive y reinicio del reloj del gateway. BB-002–004 están compilados, pendientes de carga. La prueba real y sus límites se detallan al principio de TEST_REPORT.md.

- [Auditoría, entorno y plan](AUDIT_AND_PLAN.md)
- [Cableado y red](WIRING_AND_NETWORK.md)
- [Configuración y carga](COMMISSIONING.md)
- [Funciones, navegación y compatibilidad KS5002/KE3059](FEATURES.md)
- [Protocolo y seguridad](PROTOCOL.md)
- [Diagnóstico](TROUBLESHOOTING.md)
- [Pruebas y aceptación](TEST_REPORT.md)

El firmware IR original sigue disponible sin activar Wi-Fi. Los seis shows, símbolos y controles IR se conservan; la web ejecuta las seis escenas existentes y añade modos de sensores y efectos. La opción Wi-Fi usa el mismo sketch y los mismos controladores, no otra copia del firmware.

## Uso diario

El gateway libera el robot tras **60 segundos sin actividad**, aunque la página siga abierta y reciba PING. Detiene el robot, reproduce una despedida y termina la sesión de conducción del visitante. La web vuelve a la galería y otra persona puede conducir después del ACK de parada. El administrador conserva su panel.

Las acciones sobre el mando, la carga de bloques MIDI y la reproducción MIDI confirmada por el robot cuentan como actividad. Al terminar o detener la música empieza un nuevo plazo de 60 segundos. Los PING, la consulta de estado y los LEASE automáticos no renuevan el plazo.

Gateway-1.4.1-thriller incluye el MIDI original aportado por el usuario dentro de su flash. En **Conducir → Personalizar → Tu música MIDI**, «Reproducir Thriller · Michael Jackson» prepara la pista del canal 4 y la carga/reproduce en el robot con un solo toque. No exige seleccionar un archivo del teléfono ni conexión a Internet. Omite el silencio inicial de esa pista; el selector permite elegir otros canales. El original precargado sobrevive al reinicio del gateway. El robot conserva en RAM la pista enviada, por lo que el botón vuelve a cargarla cuando se usa.

Para música: **Conducir → Personalizar → Tu música MIDI → Elegir archivo MIDI → Pista musical → Cargar y reproducir**. El buzzer reproduce una voz de la pista elegida, sin voz humana ni instrumentos reales. Admite MIDI estándar 0/1 con tiempo PPQN, archivos de hasta 1 MB, hasta 4096 eventos y cinco minutos; la interfaz avisa si recorta. El archivo se interpreta en el teléfono y se envían notas por bloques confirmados por el robot. La reproducción sucede localmente, sin depender del ritmo de la red. «Detener música», STOP y la liberación cancelan la reproducción. La canción permanece en RAM hasta reemplazarla o reiniciar; no se escribe en flash. También durante una canción se libera el control tras un minuto sin interacción. Requiere firmware de robot bfcs-1.3.0-midi; BB-001 y el gateway ya están cargados. BB-002–004 están compilados y pendientes de carga.

El gateway actual usa ESP32-S3-WROOM-1 con LED verde en GPIO4 y rojo en GPIO5. `bash tools/build_firmware.sh gateway` selecciona la flash de 16 MB y PSRAM OPI de 8 MB verificadas en esta placa.

BB-001 centra automáticamente el cabezal a 1205 µs al arrancar y espera dos segundos antes de habilitar la distancia. Sus extremos medidos son izquierda 1995 µs y derecha 500 µs. El servo proporciona una posición ordenada, sin realimentación de ángulo a la ESP32. La web muestra la espera y descarta distancias durante movimiento o asentamiento del cabezal.

La revisión gateway-1.3.0-s3 confirma cada asignación y liberación con su versión de propiedad. La web conserva su conexión al volver al carrusel y descarta actualizaciones anteriores a una operación confirmada. Una nueva conexión de la misma sesión sustituye la anterior y libera su reserva mediante STOP. La pérdida de heartbeat libera la reserva tras 1200 ms. Los comandos de motor conservan su TTL de 250 ms y la web suspende la conducción si deja de recibir respuestas durante 350 ms.

1. Encienda el gateway; verde fijo indica inicialización correcta. Rojo intermitente indica robots ausentes o sin confirmación de parada.
2. Encienda los robots. Deben aparecer BB-001…BB-004 con estado ONLINE.
3. Conecte los teléfonos y el ordenador a `BeetleBot-Fleet` **sin contraseña Wi-Fi** y abra `http://192.168.4.1/`. Se muestra el loader con XJTLU y el robot, seguido del carrusel de selección.
4. Cada navegador recibe una sesión automática al abrir la página. Deslice las tarjetas para elegir un robot libre. La foto real y su estado indican Libre, Ocupado, Bloqueado o Sin conexión.
5. Pulse «Conducir». El gateway asigna el robot de forma exclusiva antes de abrir el mando. Las unidades ocupadas o sin confirmación de comunicación tienen el botón deshabilitado. Los enlaces directos también comprueban la asignación.
6. Arrastre el joystick. La distancia al centro regula la velocidad y su posición mezcla ambas ruedas. Soltar, cancelar el toque o perder el foco detiene el movimiento.
7. «Bloquear mando» pausa el control conservando la asignación durante esa sesión. «Desbloquear mando» permite continuar tras confirmar STOP. Las seis escenas aparecen en el mando como botones1–6. Los botones I, O, T y corazón muestran los símbolos7–9 y0. Las pestañas añaden modos automáticos, efectos y sensores.
8. «Dejar de conducir», volver desde el navegador, cerrar la página o perder su conexión libera el robot y solicita STOP. Pasar la página a segundo plano también cierra su control. Una nueva persona puede conducir después de la confirmación de parada. La asignación vive en RAM durante la sesión.
9. «Acceso» abre exclusivamente el formulario de administrador. Usuario admin y contraseña configurada, showcase `admin 123` con espacio. Conserva métricas, sesiones, asignaciones, eventos y bloqueo de dispositivos. Bloquear un dispositivo libera y detiene su robot. STOP ALL para y libera la flota.
10. El administrador puede descargar el QR de acceso. Conecte primero el teléfono a BeetleBot-Fleet y escanee el QR para abrir la web.

La revisión actual utiliza PBKDF2-SHA256 de1000 iteraciones solo para admin, con hash y sal. Las sesiones automáticas de visitantes no usan KDF. Se mantiene el límite de intentos, sesiones aleatorias, caducidad, propiedad exclusiva, secuencias y watchdog. El cambio de acceso está solicitado expresamente para esta red local de laboratorio.

La vista pública y de operador omite métricas y tablas; admin conserva el dashboard completo. El joystick requiere firmware de robot `bfcs-1.1.0-joy` o posterior; las funciones de producto requieren `bfcs-1.4.0-product`, que anuncia `differential:true`; un robot antiguo no recibe órdenes diferenciales y se muestra el aviso de actualización.

El panel ofrece **English, Español y 简体中文**, con selector de idioma y tema claro/oscuro en la cabecera. Recuerda ambos ajustes en ese navegador y toma inicialmente su idioma/tema de sistema. Incorpora los logos transparentes XJTLU suministrados por el usuario, azul marino en tema claro y blanco en tema oscuro, junto con la fotografía real del robot. Los recursos optimizados están en `web/assets/`. Todos los recursos van dentro de la flash del gateway y funcionan sin Internet.

Usa tipografía de sistema y CSS local: capas neutras, acento azul, tarjetas, jerarquía y controles inspirados en [Carbon](https://carbondesignsystem.com/guidelines/color/overview/) y las [guías de Apple](https://developer.apple.com/design/human-interface-guidelines/layout). No descarga fuentes ni frameworks.

Las flechas IR no sustituyen a un operador Wi-Fi mientras existe una orden de red vigente. OK IR siempre cancela el movimiento local. Para usar IR de nuevo, detenga/libere el control web y espere a que termine su permiso. Las rutinas IR siguen siendo autónomas, como en el firmware original.

El AP abierto permite asociarse sin clave de red. La contraseña de admin, habilitación de dispositivos, propiedad exclusiva y autenticación HMAC de robots se mantienen. Para aplicar el joystick se deben cargar **gateway y los cuatro robots** con los nuevos binarios. Si un teléfono conserva la conexión WPA2 anterior, olvide esa red y vuelva a seleccionar BeetleBot-Fleet.
