#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/bfcs/DEMO.md"
# Demo de la flota

Entra como administrador y pulsa **Demo**, junto a STOP ALL. La presentación dura aproximadamente un minuto. Los cuatro robots deben estar conectados, sin operador, detenidos y con firmware `bfcs-1.5.0-demo` o posterior compatible. El gateway requiere `gateway-1.6.0-demo`. El panel indica qué unidades necesitan actualización; no inicia una presentación incompleta.

## La presentación

1. Cuenta atrás de tres segundos.
2. Los cuatro retroceden durante dos segundos y hacen una pausa.
3. BB-001 y BB-003 giran a su izquierda; BB-002 y BB-004 a su derecha. Se saludan por parejas con pequeños giros en el propio eje.
4. Regresan a la orientación frontal y saludan al público, también sobre su eje.
5. Actúan por turnos: I, O, T y corazón. Cada uno tiene un baile y una melodía original distintos. Al acabar su solo mantiene su identidad mientras actúan los demás.
6. Avanzan dos segundos para aproximarse a la fila inicial.
7. El protagonismo visual pasa I → O → T → ♥ dos veces. El cierre combina destellos en las matrices, una onda de color y brillo con respiración suave. Terminan detenidos, con I/O/T/♥ fijos y respiración RGB.

Los solos y los saludos giran sobre el eje, sin desplazamientos de baile hacia delante o atrás. La demo no mueve el servo. BB-004 fue calibrado por separado el 2026-11-23 con pulsos izquierda/centro/derecha de 1831/1430/1023 µs y centrado al arrancar. Los cambios de símbolo de la demo no escriben NVS; BB-002 sigue arrancando con O.

## Antes de usar movimiento

Por defecto, **Incluir movimiento calibrado** está desmarcado: se reproducen luces, matrices y música con las ruedas detenidas. Esa versión recorre las mismas etapas para revisar el ritmo de la presentación.

Para habilitar la coreografía física, mide cuánto tarda **cada robot** en girar 90° a izquierda y derecha, con esfuerzo de rueda 90/255, sobre el suelo donde se hará la presentación. Introduce los ocho tiempos en milisegundos. No se suministran tiempos supuestos: las casillas empiezan vacías. El panel admite 100–3000 ms por giro y guarda los valores de ese navegador asociados a la MAC de cada placa. Una placa distinta no hereda su calibración.

No hay encoders ni medida automática del ángulo. Los 90° y la vuelta al punto inicial son aproximaciones por tiempo, sujetas al suelo, batería y mecánica. Los comandos salen del mismo reloj del gateway, pero su recepción por Wi-Fi no es simultánea ni se ha medido todavía la precisión física del conjunto.

Vistos desde el público, coloca los robots **1 · 2 · 3 · 4** de izquierda a derecha, mirando al público. Deja espacio detrás para la reversa y separación entre unidades. Apaga cualquier robot anterior que conserve un ID duplicado.

## Parar

**Detener demo**, **STOP ALL**, Escape desde el panel o **OK en cualquier mando IR** cancelan la presentación. Cada robot actualizado retiene la parada IR o del watchdog: los paquetes DRIVE que ya estaban en tránsito no pueden reanudarla. Un nuevo STOP autenticado debe confirmar primero la parada antes de otra ejecución.

La pérdida del administrador, de un robot, un reinicio de placa, un fallo de envío o un retraso del coordinador también cancelan toda la demo. El watchdog de cada robot mantiene el límite local de movimiento. Tras una cancelación no intentan volver solos a su lugar; recolócalos antes de reiniciar la coreografía.

Durante la demo quedan bloqueadas las reservas y las órdenes individuales. La preparación espera confirmación de STOP de las cuatro unidades y el cierre confirma las órdenes que dejan las identidades fijas. La ausencia de una unidad impide iniciar, incluso en modo sin movimiento.

## Evidencia de esta revisión

El 2026-11-21 se cargó y verificó el firmware del gateway y de BB-001, BB-002, BB-003 y el KS5002 de reemplazo BB-004. Los cuatro arranques anunciaron `bfcs-1.5.0-demo`; el gateway reconoció la capacidad Demo de las cuatro unidades. BB-002 conserva O en cada encendido y BB-004 tenía el servo desactivado en esa revisión; se habilitó tras la calibración del 2026-11-23. El acceso real rechazó DEMO_START/DEMO_STOP de visitante y el inicio con tiempos de giro ausentes. Las fuentes web servidas por el gateway coincidieron con los archivos locales.

La prueba conjunta sobre las cuatro unidades se dejó **pendiente por petición del usuario**. No se ejecutó la coreografía física ni se midieron los ocho tiempos de giro. En la última consulta BB-001 y BB-003 estaban online; BB-002 y BB-004 estaban offline. La disponibilidad cambia al encender o apagar cada unidad.

`build/validation/demo-2026-11-21/` contiene las pruebas de la secuencia nominal, exclusividad, calibración ausente, reloj desbordado, barrera STOP, cancelación por IR/watchdog/red y compilaciones. `output/playwright/` contiene la revisión de interfaz con datos simulados. Esas pruebas no acreditan giros físicos de 90°, alineación final, sincronía ni separación entre robots; requieren una sesión con las cuatro unidades.
