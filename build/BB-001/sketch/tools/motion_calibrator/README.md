#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tools/motion_calibrator/README.md"
# Calibrador de movimiento por USB

La herramienta mide **un robot cada vez**, sin depender de la red Wi-Fi del gateway. Para ensayar directamente las fases de la presentación desde Administración, usa [Demo test](../../docs/bfcs/DEMO.md#demo-test-preparar-un-carrito-cada-vez). Esta consola USB sigue disponible para medir sin red. Requiere el firmware con consola `MOTION` y Python 3; no usa paquetes externos.

```bash
python3 tools/motion_calibrator/app.py --open
```

Abre <http://127.0.0.1:8790/>. Cierra cualquier monitor serie o calibrador del servo que tenga ocupado el USB. Selecciona el robot y pulsa **Conectar robot**. Conectar solo consulta el estado; la pantalla debe mostrar su ID y MAC antes de permitir una prueba. Un gateway no responde como robot.

1. Coloca el robot en el suelo de la presentación, con espacio libre, y marca su posición y orientación inicial.
2. Elige izquierda/derecha de **45° o 90° en su propio eje**, avance o reversa. La potencia de giro es 90/255; avance y reversa usan 80/255, como la Demo.
3. Ajusta la **duración del ensayo**, de 100 a 5000 ms, y pulsa **Ejecutar ensayo**. El tiempo elegido aún no es una medida. Para una recta, indica también la distancia que quieres conseguir.
4. Si el resultado no alcanza el ángulo o recorrido deseado, recoloca el robot, ajusta el tiempo y repite. No se deduce 45° a partir de 90°: cada dirección y ángulo se mide por separado.
5. Solo después de que termine normalmente (**DONE**), confirma lo observado y pulsa **Guardar medida**. Para rectas, mide e introduce los centímetros recorridos realmente. Una prueba interrumpida por STOP, IR o watchdog no se puede guardar.
6. Repite para cada robot y descarga el JSON o copia el resumen. Las medidas se guardan únicamente en ese navegador, asociadas a la **MAC**, no al puerto USB. Se pueden exportar perfiles incompletos para continuar más tarde. Elimina el perfil de una placa sustituida para evitar IDs duplicados en la importación.

Las ruedas se detienen al vencer el tiempo en el propio firmware. **STOP**, Escape, OK del mando IR, ocultar/cerrar la página o perder los latidos del navegador cancelan el ensayo. El servidor transmite PING aproximadamente cada 100 ms solo mientras el navegador renueva su permiso y recibe lecturas recientes del robot. Tras 350 ms sin navegador o sin respuesta USB envía STOP y deja de renovar; el firmware conserva además su corte local de 500 ms. El servidor no mantiene un movimiento vivo por sí solo si la página desaparece. Al terminar el servidor también solicita STOP.

Los ángulos y distancias son observaciones tuyas: el robot no tiene encoders. El tiempo guardado es `elapsed_ms` que informó el firmware al terminar, y puede superar unos milisegundos al tiempo solicitado. El JSON no rellena medidas ausentes ni estima distancias por tiempo.

Formato: `BFCS-motion-calibration-v1`. Cada perfil incluye ID, MAC, esfuerzos fijos, tiempos independientes izquierda/derecha 45° y 90°, tiempo y distancia de avance/reversa, y las muestras confirmadas. Las casillas sin medir se exportan como `null`.

## Pruebas sin hardware

```bash
python3 tools/motion_calibrator/test_app.py
```

Usan pseudoterminales: conexión sin movimiento, identidad obligatoria, secuencia de ensayo tomada del firmware, límites, permiso del navegador, parada/desconexión, rechazo de latidos antiguos, origen HTTP y guardado exclusivo de ensayos DONE confirmados. No acreditan ángulos o recorridos físicos.
