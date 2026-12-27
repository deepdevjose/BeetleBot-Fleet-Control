#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tools/servo_calibrator/README.md"
# Calibrador manual del servo

Ejecutar desde la carpeta del proyecto con Python 3.

```bash
python3 tools/servo_calibrator/app.py --open
```

Abrir <http://127.0.0.1:8788/>. Conectar el BeetleBot por USB, seleccionar su puerto y pulsar **Conectar robot**. El robot debe responder a `SERVO STATUS`. Conectar consulta el estado sin activar la señal.

Pulsar **Activar pulso en G4** aplica el valor seleccionado, aunque el deslizador todavía no se haya movido. En firmware con el servo automático deshabilitado, esto permite calibrarlo manualmente en GPIO4 sin habilitar los ángulos ni las rutinas del cabezal. BB-004 ya tiene la calibración medida 1831/1430/1023 µs y el modo automático habilitado desde el 2026-11-23. 1500 µs es solo un pulso nominal de partida, no un centro medido. No se reutilizan los límites del robot 4 anterior.

Mover el deslizador entre 500 y 2500 µs. Los botones permiten ajustar 1 o 10 µs. El campo **Pulso informado por el robot** muestra el valor que informa la placa después de activar una salida. Cuando el cabezal esté quieto en cada posición, pulsar **Marcar izquierda**, **Marcar centro** o **Marcar derecha**. **Copiar valores** prepara las tres lecturas para compartirlas.

**Desactivar servo** retira la señal. Desconectar desde la página o terminar el servidor con Ctrl+C también envía esa orden. Cerrar el monitor serie de Arduino antes de conectar esta herramienta.

La herramienta usa exclusivamente `SERVO STATUS`, `SERVO PULSE` y `SERVO OFF`. Las marcas se guardan en el navegador. El firmware y su calibración persistente se conservan.
