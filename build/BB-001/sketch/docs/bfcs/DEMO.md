#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/bfcs/DEMO.md"
# Demo de la flota

Entra como administrador y pulsa **Demo**, junto a STOP ALL. La versión de luces y música dura aproximadamente un minuto; con mediciones la duración se adapta para completar los giros de cada unidad. Los cuatro robots deben estar conectados, sin operador y detenidos. El gateway actual es `gateway-1.8.0-demo-test`; el movimiento requiere robots con `bfcs-1.6.0-motion` y capacidad Demo 2. El modo visual sigue admitiendo las versiones anteriores compatibles. El panel indica qué unidades necesitan actualización; no inicia una presentación incompleta.

## Demo test: preparar un carrito cada vez

En Administración, **Demo test** permite seleccionar un solo BB-001, BB-002, BB-003 o BB-004. Los otros tres pueden estar apagados. La prueba exige que el elegido esté conectado, libre, detenido y con capacidad Demo 2; no se envían comandos a los demás. Una Demo completa y una prueba individual no pueden ejecutarse a la vez. Si otro carrito conectado está moviéndose o ejecutando un programa, termina primero esa actividad.

Carga su perfil guardado o ajusta sus seis tiempos: 45° izquierda/derecha, 90° izquierda/derecha, reversa y avance. Se mantienen las potencias originales de la Demo: 90/255 al girar y 80/255 en recta. Los centímetros son una anotación opcional de lo que observas, sin conversión automática a tiempo. Los borradores se asocian a la MAC de cada unidad; cambiar de carrito o recibir telemetría no debe borrar lo que estás editando.

Puedes probar un giro aislado de 45° o 90°, reversa, giro hacia la pareja, saludo por parejas, volver al frente, saludo al público, solo, avance, animaciones o la secuencia individual completa. Las fases reproducen los movimientos, matrices y melodías de la coreografía común. El solo corresponde a la identidad del carrito elegido. Las animaciones se prueban siempre con las ruedas detenidas.

Para probar **giro hacia la pareja** o una **secuencia completa**, coloca primero el carrito mirando al público. **Volver al frente** presupone que acabas de ejecutar el giro hacia la pareja: BB-001/003 miran hacia su izquierda, BB-002/004 hacia su derecha. Los saludos comienzan y terminan nominalmente mirando a la misma dirección. Cada prueba termina detenida; las fases aisladas conservan su posición final para que puedas continuar con la siguiente o medirla. Si repites un giro aislado, recoloca antes el carrito en su orientación de referencia.

Guarda explícitamente los ajustes del elegido para que la Demo conjunta use ese mismo perfil en este navegador. Marca la validación individual solo después de observar el resultado real; editar un número vuelve a dejarlo pendiente de validar. Exporta el JSON si quieres conservar una copia o importar las medidas en otro navegador. Guardar, elegir otro carrito, cargar un perfil y exportar no inician las ruedas.

Los campos permiten afinar el tiempo, pero el coordinador actúa aproximadamente cada 20 ms y los comandos llegan por Wi-Fi: escribir un milisegundo adicional no garantiza un cambio físico de un milisegundo ni precisión milimétrica. No existe medición automática de posición o ángulo. Comprueba el resultado sobre el suelo y con la batería que usarás en la presentación.

**Detener prueba**, **STOP ALL**, Escape u **OK del mando** detienen la ejecución. Pérdida de conexión, watchdog, cambio de MAC o reinicio del elegido también cancelan. Tras una cancelación no se hace un retorno automático: recoloca el carrito antes de repetir.

## Medir giros y recorridos

Usa el [calibrador de movimiento por USB](../../tools/motion_calibrator/README.md) en el ordenador: `python3 tools/motion_calibrator/app.py --open`, dirección `http://127.0.0.1:8790/`. Mide un robot cada vez, en el suelo donde hará la presentación. Conectar consulta ID/MAC sin mover las ruedas. El usuario inicia cada ensayo, comprueba el ángulo o los centímetros reales y guarda únicamente los que terminan normalmente.

El robot usa su propio reloj para detenerse al cumplirse la duración, con un máximo de cinco segundos por ensayo y parada local si se pierden los latidos. La duración real informada se guarda junto con la observación del usuario. Se miden por separado izquierda/derecha de 45° y 90°, y tiempo/distancia de avance y reversa. No se deducen medidas ausentes. Los informes se vinculan a la MAC de cada placa; la copia provisional entre unidades se hace únicamente por petición explícita del usuario.

Exporta el JSON `BFCS-motion-calibration-v1` y cárgalo en **Importar mediciones** dentro de Demo. Se pueden unir informes parciales de varios robots. El panel muestra los datos pendientes y solo habilita el perfil cuando los seis tiempos estén completos para las cuatro placas registradas; los centímetros son anotaciones opcionales. En ese modo cada robot usa sus tiempos de reversa/avance; si se eligieron distancias distintas, el retorno no coincide necesariamente con el punto inicial. Los saludos usan giros medidos de 45° + 90° en sentido contrario + 45° para recuperar la orientación, con ventanas de tiempo suficientes para completarlos.

## La presentación

1. Cuenta atrás de tres segundos.
2. Los cuatro retroceden según su medición de reversa y hacen una pausa; en el modo manual anterior, la reversa conserva dos segundos.
3. BB-001 y BB-003 giran a su izquierda; BB-002 y BB-004 a su derecha. Se saludan por parejas con pequeños giros en el propio eje.
4. Regresan a la orientación frontal y saludan al público, también sobre su eje.
5. Actúan por turnos: I, O, T y corazón. Cada uno tiene un baile y una melodía original distintos. Al acabar su solo mantiene su identidad mientras actúan los demás.
6. Avanzan según su medición de avance; el modo manual anterior conserva dos segundos.
7. El protagonismo visual pasa I → O → T → ♥ dos veces. El cierre combina destellos en las matrices, una onda de color y brillo con respiración suave. Terminan detenidos, con I/O/T/♥ fijos y respiración RGB.

Los solos y los saludos giran sobre el eje, sin desplazamientos de baile hacia delante o atrás. La demo no mueve el servo. BB-004 fue calibrado por separado el 2026-11-23 con pulsos izquierda/centro/derecha de 1831/1430/1023 µs y centrado al arrancar. Los cambios de símbolo de la demo no escriben NVS; BB-002 sigue arrancando con O.

## Antes de usar movimiento

Por defecto, **Incluir movimiento calibrado** está desmarcado: se reproducen luces, matrices y música con las ruedas detenidas. Esa versión recorre las mismas etapas para revisar el ritmo de la presentación.

Para habilitar la coreografía física, importa el perfil de las cuatro placas y selecciona **Perfil medido: 45°, 90° y recorridos**. Se conservan tiempos independientes por sentido, con giro a potencia 90/255 y rectas a 80/255. Los tiempos admitidos son 100–6000 ms y se guardan en ese navegador por MAC. El modo manual anterior permite introducir solo ocho tiempos de 90°; sus saludos son aproximados y sus rectas duran dos segundos.

**Perfil común de prueba solicitado por el usuario:** BB-001 giró 45° en 600 ms y 90° en 1100 ms, tanto a izquierda como a derecha; recorrió 10 cm en 700 ms en reversa y 10 cm en 700 ms hacia delante, retornando a su posición según la observación del usuario. Estos valores están en `config/motion_calibration.json`. El botón **Cargar perfil de prueba** los importa para las cuatro MAC registradas sin iniciar las ruedas. Los perfiles de BB-002–004 están marcados como copiados de BB-001 y pendientes de validación; no son mediciones de esas placas. Cargar el perfil de prueba conserva un perfil completo independiente ya medido para la misma MAC. El movimiento sigue requiriendo marcar la casilla y pulsar **Iniciar demo**. La prueba debe comprobar cada unidad y la alineación final antes de dar por válidos los valores copiados.

No hay encoders ni medida automática del ángulo. Los 90° y la vuelta al punto inicial son aproximaciones por tiempo, sujetas al suelo, batería y mecánica. Los comandos salen del mismo reloj del gateway, pero su recepción por Wi-Fi no es simultánea ni se ha medido todavía la precisión física del conjunto.

Vistos desde el público, coloca los robots **1 · 2 · 3 · 4** de izquierda a derecha, mirando al público. Deja espacio detrás para la reversa y separación entre unidades. Apaga cualquier robot anterior que conserve un ID duplicado.

## Parar

**Detener demo**, **STOP ALL**, Escape desde el panel o **OK en cualquier mando IR** cancelan la presentación. Cada robot actualizado retiene la parada IR o del watchdog: los paquetes DRIVE que ya estaban en tránsito no pueden reanudarla. Un nuevo STOP autenticado debe confirmar primero la parada antes de otra ejecución.

La pérdida del administrador, de un robot, un reinicio de placa, un fallo de envío o un retraso del coordinador también cancelan toda la demo. El watchdog de cada robot mantiene el límite local de movimiento. Tras una cancelación no intentan volver solos a su lugar; recolócalos antes de reiniciar la coreografía.

Durante la demo quedan bloqueadas las reservas y las órdenes individuales. La preparación espera confirmación de STOP de las cuatro unidades y el cierre confirma las órdenes que dejan las identidades fijas. La ausencia de una unidad impide iniciar, incluso en modo sin movimiento.

## Evidencia de esta revisión

Actualización del 2026-11-23: se eliminó DRIVE de la demo visual y se corrigió que DRIVE(0,0) armara un watchdog aunque las ruedas estuvieran detenidas. Se redujeron las órdenes redundantes de matrices/brillo y se corrigió el timestamp por datagrama del gateway. La simulación del coordinador pasó de 7888 a 1805 órdenes en 61,4 s; no es una medición de radio física. Los movimientos no cero conservan su caducidad y parada local. La causa histórica de que desapareciera el AP no quedó demostrada; la telemetría nueva registra el motivo de reinicio.

Pruebas del firmware, consola MOTION, pseudoterminal del calibrador, importación por MAC y coreografía medida están en `build/validation/motion-calibration-2026-11-23/`. Los tiempos/ángulos/distancias reales siguen siendo mediciones del usuario. El gateway y BB-001 se actualizaron inicialmente para medir el robot 1. Tras recibir esas medidas y la petición de compartirlas como prueba, se cargó `gateway-1.7.1-trial-profile` y se actualizaron por USB BB-002, BB-003 y BB-004 a `bfcs-1.6.0-motion`. Se verificaron MAC, escritura, arranque y ruedas inactivas; BB-002 conserva O, BB-003 T y BB-004 su servo 1831/1430/1023 µs. El gateway sirve el perfil común canónico mediante el botón explícito. La coreografía física con estos valores queda pendiente de prueba del usuario; evidencia de esta carga en `build/validation/shared-motion-profile-2026-11-23/`.

El 2026-11-21 se cargó y verificó el firmware del gateway y de BB-001, BB-002, BB-003 y el KS5002 de reemplazo BB-004. Los cuatro arranques anunciaron `bfcs-1.5.0-demo`; el gateway reconoció la capacidad Demo de las cuatro unidades. BB-002 conserva O en cada encendido y BB-004 tenía el servo desactivado en esa revisión; se habilitó tras la calibración del 2026-11-23. El acceso real rechazó DEMO_START/DEMO_STOP de visitante y el inicio con tiempos de giro ausentes. Las fuentes web servidas por el gateway coincidieron con los archivos locales.

En la revisión del 2026-11-21, la prueba conjunta se dejó **pendiente por petición del usuario**. Posteriormente el usuario probó la Demo y comunicó cortes de watchdog/red; no se atribuyó una causa de radio sin evidencia. La revisión actual de movimiento y perfil común está lista para su prueba física. La disponibilidad cambia al encender o apagar cada unidad.

`build/validation/demo-2026-11-21/` contiene las pruebas de la secuencia nominal, exclusividad, calibración ausente, reloj desbordado, barrera STOP, cancelación por IR/watchdog/red y compilaciones. `output/playwright/` contiene la revisión de interfaz con datos simulados. Esas pruebas no acreditan giros físicos de 90°, alineación final, sincronía ni separación entre robots; requieren una sesión con las cuatro unidades.
