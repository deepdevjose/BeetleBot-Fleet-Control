#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/bfcs/TROUBLESHOOTING.md"
# Diagnóstico

| Síntoma | Comprobación / acción |
|---|---|
| No aparece el SSID | Identifique la placa gateway, alimentación y boot a 115200. Rojo fijo: fallo de NVS/AP/socket/tarea. Busque el mensaje anterior al fallo. |
| El móvil pide una clave Wi-Fi | La revisión nueva usa AP abierto. Si conserva el perfil WPA2 anterior, olvide BeetleBot-Fleet y selecciónelo otra vez. Compruebe que cargó el binario nuevo del gateway; UART debe indicar auth=OPEN. |
| Hay SSID pero el noveno equipo no recibe IP | Confirme robots estáticos .11–.14, DHCP desde .100 y que solo los cinco navegadores solicitan concesión. El SDK instalado solo tiene ocho slots DHCP. No basta con configurar max_connection=10. |
| Robot no registrado | Mismo SSID y modo abierto (firmware nuevo en ambos), además de la misma clave HMAC en gateway/robot; ID/profile correctos, MAC provisionada correcta, IP estática única, puerto4210 libre. Revisar error de identidad NVS. |
| ONLINE pero «CONFIRMANDO» | Falta ACK de STOP. No mover manualmente para «desbloquear». Revise tráfico UDP, HMAC/epoch, interferencia, alimentación, contador ACK timeout y reloj. |
| El robot vuelve tras reinicio, pero no responde al operador anterior | Es intencionado: no se recupera propiedad automáticamente. Debe completar registro/STOP y solicitar control otra vez. |
| Joystick deshabilitado en robot antiguo | Cargue el binario del ID correcto de esta revisión. HELLO debe anunciar differential=true. El gateway no envía DRIVE a un firmware antiguo. |
| Robot ocupado | Administrador puede liberar/revocar. CLAIM no transfiere silenciosamente un propietario existente. |
| Botón Entrar queda bloqueado / 401 en consola | El firmware inicial consultaba `/api/me` sin cookie y recibía401 normal. El login real es `/api/login`: se reprodujo un timeout de20 s. La revisión actual reduce el KDF admin a1000 iteraciones y elimina contraseñas de operador; login admin medido275 ms, operador22 ms en el registro del ESP32. Las peticiones caducan a8 s y el botón se recupera. |
| USB aparece pero no se puede abrir | Revisar kernel: CP2102 `Unable to enable UART`, error-71/Device not accepting address son fallos de comunicación USB, no credenciales. No cargar con el enlace inestable. |
| Inicio de sesión rechazado | Operadores no usan contraseña: comprobar bloqueo y si el perfil ya está conectado. Admin usa la contraseña configurada; espacio en admin showcase. Esperar60 s si hay rate limit. |
| AUTH_BUSY / error de socket al cargar varias páginas | Cola KDF de dos pendientes; reintente. Evite pestañas duplicadas por cuenta. Verifique heap/sockets en la campaña física. |
| WS se cierra con sesión válida | Una conexión por sesión; cierre pestañas duplicadas. Abrir `http://192.168.4.1`, no hostname alternativo. Se necesita ticket AUTH vigente de un solo uso; recargar tras actualizar el gateway. UI y gateway deben tener la misma versión. |
| Se detiene al cambiar de app | Comportamiento de seguridad: perder foco detiene el movimiento. Ocultar la página cierra el socket, libera el robot y solicita STOP. Al volver se puede elegir nuevamente una unidad libre. No desactive el watchdog para evitarlo. |
| Movimiento intermitente | Revise PONG/ACK RTT, huecos de secuencia, canal, intensidad/competencia Wi-Fi y alimentación. El TTL250 ms es deliberado. No aumente límites sin medir antes latencia y parada. |
| No aparecen seguimiento/evasión de objetos | Se retiraron por decisión del usuario. Solo se conservan línea y luz. `ROBOT STATUS` a115200 sigue siendo una consulta sin movimiento para modo, DIR/PWM y sensores. |
| Las flechas IR se ignoran | Hay una orden/permiso Wi-Fi activo. OK IR siempre está disponible. Detenga/libere desde la web, espere400 ms y seleccione el robot por IR. |
| La rutina no continúa con un LEASE nuevo | Una rutina vencida o cancelada no se reinicia por KEEPALIVE. Pulse de nuevo el botón de rutina después de recuperar control. |
| Matriz «no guarda» en el primer arranque | `bb-fleet` es el almacenamiento original; antes del primer guardado puede no existir. Es independiente de `bfcs-id` y `bfcs-auth`. Compruebe guardar símbolo y reinicio en cada robot; no se ha validado físicamente esa persistencia aquí. |
| Pines25/26 no actúan como LEDs en un robot | La indicación corresponde solo al gateway adicional. En robots son motores. No modifique sus conexiones. |
| Un robot gira al revés o demasiado rápido | Eleve ruedas y contraste DIR/PWM contra la tabla y su placa real. El perfil compartido proviene de las fuentes, no de inspección física. No invierta pines al azar ni cargue toda la flota. |
| El teléfono abandona la Wi-Fi | Seleccione permanecer conectado sin Internet; desactive el cambio automático a datos para esta red si el dispositivo lo ofrece. No hace falta acceso externo. |
| Rojo intermitente con un solo robot encendido | Normal: se esperan los cuatro y los ausentes producen degradación. El robot saludable puede usarse tras su confirmación STOP. |

Para comunicar un fallo, guarde: ID/modelo/MAC (sin claves), versión, salida de boot sin secretos, síntomas, número de estaciones y JSON de mediciones. Un binario compilado o una carga verificada no demuestra que las ruedas/LEDs/sensores funcionen.

Revisión de producto: si Drive caduca, la UI libera el indicador de conexión y permite reintentar. Si un gesto pierde captura o WebSocket falla/se satura, se borra el movimiento pendiente; no se reenvía al reconectar. Los colores pendientes se agrupan y los errores temporales de efectos no cancelan una conducción válida. La activación automática espera confirmación; una segunda pulsación manda STOP incluso si la primera seguía pendiente.
