#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/docs/SHOWCASE.md"
# Showcase de Smart Manufacturing & Autonomous Systems Lab

Se conservan las flechas y los símbolos manuales: **7 = I, 8 = O, 9 = T, 0 = corazón**. Los dibujos originales, su orientación y su guardado se mantienen. Las escenas son temporales y al terminar recuperan el símbolo elegido.

| Botón | Escena | Ruedas | Duración |
|---|---|---|---|
| 1 | Saludo: aparece el símbolo con destellos y melodía | Saludo original | 4 s |
| 2 | Órbita: un punto recorre el contorno del símbolo, luces y melodía | Giros originales | 4.48 s |
| 3 | Fiesta IoT: ecualizador y símbolos que rebotan, luces y melodía | Baile original | 7.68 s |
| 4 | **Firma IoT.** I → O → T → ♥ desfilan con un color y una nota por símbolo. El corazón late dos veces. En grupo, cada carro presenta su letra o corazón por turno. | Quietas | 10,88 s |
| 5 | **Radar.** La cabeza barre el frente con un eco en la matriz. Una mira parpadea y da paso a una cara que guiña. | Quietas | 8 s |
| 6 | **Fábrica en marcha.** Una prensa anima una pieza sobre una cinta, confirma el ensamblaje y da paso al nombre completo del laboratorio y a IOT. El final vuelve a reunir I / O / T / ♥. | Dos giros breves en individual. En grupo, solo se mueven las cabezas por turno. | 30,08 s |

Cada pulsación ejecuta la escena una vez. En modo grupal, el carro ID 1 lleva los sonidos principales de las escenas 4 a 6. En los relevos, suena un carro por turno y se ilumina con su propio color.

[Vista animada de las escenas 4, 5 y 6](showcase-preview.gif). Muestra las matrices simuladas. Cada carro ejecuta una escena a la vez.

**OK detiene ruedas, pantalla de show y sonido.** Una flecha cancela la escena y toma el control. Un símbolo manual, otro show, `*` o `#` también cancela la escena anterior.

En el **5**, la cabeza hace **centro → −45° → +45° → centro** durante los primeros 4 segundos. Después, la mira y la cara completan la escena. El dibujo del radar sigue el ángulo ordenado al servo y el eco es un efecto animado. En el **6 grupal**, las cabezas saludan por orden de ID, alternando el lado con un límite de 20°. Al cancelar una escena, la cabeza vuelve suavemente al frente.

Las flechas **izquierda/derecha** tienen un giro manual más suave: una pausa de 40 ms y una subida gradual de 200 ms hasta una fuerza de mando menor (90/255 por rueda). Mantienen el giro sobre su sitio. Soltar la flecha conserva la parada por falta de señal, y **OK** cancela también la subida de fuerza. Avance, reversa y las rutinas 1–3 mantienen sus ajustes anteriores. La suavidad y el arranque deben comprobarse con las baterías y el piso del showcase.

El servo de la cabeza usa **S1 / GPIO4**, según la [guía de montaje de Keyestudio](https://docs.keyestudio.com/projects/KS5002/en/latest/docs/home.html), con 90° como frente y límites de 45°–135°. Son ángulos nominales del servo de 180° de la cabeza: falta comprobar el centro y el recorrido reales en el montaje. El radar de esta escena es una animación; no mide distancias con el ultrasonido.

## Preparar los cuatro carros

Asigna IDs 1, 2, 3 y 4 en `RobotConfig.h`, uno por carro. Selecciona cada uno con `*` y su número; usa 7, 8, 9 y 0 para dejarlos en I, O, T y corazón, respectivamente. Esa elección queda guardada al apagar.

Para una presentación de mesa, alinea los carros en orden **1 → 2 → 3 → 4** con las pantallas hacia el público. Pulsa `#` y después **4**. Cuando termine el relevo, pulsa **5** y cierra con **6**. El modo grupal sigue activo entre escenas. Los relevos usan el ID de cada carro y al final cada uno recupera su símbolo guardado.

En el piso y con espacio, `*` → ID → **6** hace un giro breve hacia cada lado al principio. El firmware ordena parar las ruedas antes del letrero. Las escenas 1 a 3 conservan sus movimientos originales. El ángulo real de cada giro depende del carro, la batería y el piso.

Apunta el control hacia los cuatro receptores. El infrarrojo no confirma recepción y las escenas pueden arrancar con pequeñas diferencias; si uno no recibe el comando, vuelve a seleccionar ese carro. No hay sincronización por radio en esta revisión.

## Interferencia al grabar con el Galaxy

El firmware anterior renovaba el movimiento con cualquier trama marcada como repetición. Ahora solo acepta NEC/NEC2 con longitud válida, sin indicadores de error y con un código del control. Las repeticiones deben corresponder al último comando aceptado y llegar con un intervalo máximo de 220 ms. Una trama rechazada rompe esa continuidad. Si el ruido interrumpe una flecha sostenida, suéltala y vuelve a pulsarla.

Samsung documenta un [sensor de enfoque láser en el S26 Ultra](https://www.samsung.com/ca/business/smartphones/galaxy-s/galaxy-s26-ultra-sm-s948wzdaxac/). Es un candidato para la interferencia observada, pendiente de comprobar en este montaje. El [decodificador NEC de IRremote](https://github.com/Arduino-IRremote/Arduino-IRremote/blob/v4.7.1/src/ir_NEC.hpp) permite revisar cómo reconoce y reconstruye repeticiones.

El filtro ayuda con tramas incorrectas, pero no elimina una saturación óptica del receptor ni distingue señales idénticas a un comando válido. Para comprobar qué ocurre:

1. Con ruedas elevadas, abre el monitor serie a 115200. Verifica flechas, suelta el control y comprueba la parada; comprueba también OK.
2. Sin tocar el control, abre la cámara, inicia la grabación y apunta al carro desde distintas posiciones. No deben arrancar las ruedas ni cambiar símbolos. Anota si aparecen mensajes `[IR FILTER]`.
3. Mientras grabas, prueba flechas y OK. Deben responder; al soltar la flecha, el firmware ordena parar tras 320 ms como máximo más el tiempo de una vuelta del bucle.
4. Compara cámara cerrada y grabando. Si el mando pierde alcance durante la grabación, cambia el ángulo del teléfono y repite. Puedes probar una pequeña visera opaca delante del receptor, dejando libre la dirección desde donde apuntas el mando. Comprueba su efecto: no todos los plásticos bloquean el infrarrojo.
5. Para filmar con las ruedas quietas, usa 4, 5 o el 6 en modo grupal. Las escenas siguen su curso si se pierde recepción. Prueba que **OK** responda desde la posición desde la que vas a grabar.

Estos pasos son una prueba pendiente, no un resultado ya observado.

## Estado de esta revisión

Las pruebas de software cubren los cuatro IDs, incluidos el relevo, la parada del 6 individual, las ruedas quietas del 6 grupal, la restauración del símbolo y el desbordamiento de `millis()`.

La última carga documentada corresponde a la versión anterior, en el **carro ID 1** el 6 de noviembre de 2026. Las nuevas escenas siguen pendientes de carga y de prueba física. Comprueba primero los giros, el centro del servo y **OK** con un carro y las ruedas elevadas. Después prueba el relevo con los cuatro en fila.
