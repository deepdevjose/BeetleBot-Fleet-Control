'use strict';
(()=>{
const messages={
  "Cargar perfil de prueba": ["Cargar perfil de prueba", "Load trial profile", "加载试用配置"],
  "Prueba: copiado de {robot}": ["Prueba: copiado de {robot}", "Trial: copied from {robot}", "试用：复制自 {robot}"],
  "Perfil de prueba": ["Perfil de prueba", "Trial profile", "试用配置"],
  "Medido": ["Medido", "Measured", "已测量"],
  "Perfiles medidos conservados: {n}.": ["Perfiles medidos conservados: {n}.", "Measured profiles preserved: {n}.", "已保留 {n} 个实测配置。"],
  "Estado": ["Estado", "State", "状态"],
  "Importar mediciones USB": ["Importar mediciones USB", "Import USB measurements", "导入 USB 测量数据"],
  "Abrir herramienta USB en este ordenador": ["Abrir herramienta USB en este ordenador", "Open the USB tool on this computer", "在此电脑上打开 USB 校准工具"],
  "Borrar perfiles importados": ["Borrar perfiles importados", "Clear imported profiles", "清除已导入配置"],
  "Robot / MAC": ["Robot / MAC", "Robot / MAC", "机器人 / MAC"],
  "Izq. / der. 45° (ms)": ["Izq. / der. 45° (ms)", "Left / right 45° (ms)", "左 / 右转 45°（毫秒）"],
  "Izq. / der. 90° (ms)": ["Izq. / der. 90° (ms)", "Left / right 90° (ms)", "左 / 右转 90°（毫秒）"],
  "Reversa medida": ["Reversa medida", "Measured reverse", "实测后退"],
  "Avance medido": ["Avance medido", "Measured forward", "实测前进"],
  "Datos de movimiento": ["Datos de movimiento", "Movement data", "运动数据"],
  "90° manual; saludos aproximados y rectas de 2 s": ["90° manual; saludos aproximados y rectas de 2 s", "Manual 90°; approximate greetings and 2 s travel", "手动 90°；近似问候动作和 2 秒直线行驶"],
  "Perfil medido: 45°, 90° y recorridos": ["Perfil medido: 45°, 90° y recorridos", "Measured profile: 45°, 90° and travel", "实测配置：45°、90° 和行程"],
  "Sin movimiento: luces, matrices y música. Con un perfil medido, cada robot usa sus tiempos de giro y sus recorridos.": ["Sin movimiento: luces, matrices y música. Con un perfil medido, cada robot usa sus tiempos de giro y sus recorridos.", "Without movement: lights, matrices and music. With a measured profile, each robot uses its own turn and travel times.", "静态模式播放灯光、点阵和音乐。使用实测配置时，每台机器人按自身的转向和行驶时间运行。"],
  "El informe no contiene una identidad y velocidades compatibles.": ["El informe no contiene una identidad y velocidades compatibles.", "The report does not contain a compatible identity and speeds.", "报告中的机器人身份或速度不兼容。"],
  "Los tiempos medidos deben estar entre 100 y 6000 ms.": ["Los tiempos medidos deben estar entre 100 y 6000 ms.", "Measured times must be between 100 and 6000 ms.", "实测时间须为 100 至 6000 毫秒。"],
  "Las distancias medidas deben ser positivas.": ["Las distancias medidas deben ser positivas.", "Measured distances must be positive.", "实测距离必须大于零。"],
  "Selecciona un informe de calibración JSON.": ["Selecciona un informe de calibración JSON.", "Choose a JSON calibration report.", "请选择 JSON 校准报告。"],
  "Formato de calibración no compatible.": ["Formato de calibración no compatible.", "Unsupported calibration format.", "不支持此校准格式。"],
  "El informe contiene robots duplicados.": ["El informe contiene robots duplicados.", "The report contains duplicate robots.", "报告中存在重复机器人。"],
  "La MAC de las mediciones no coincide con el robot conectado.": ["La MAC de las mediciones no coincide con el robot conectado.", "The measurement MAC does not match the connected robot.", "测量数据的 MAC 与已连接机器人不符。"],
  "Informes importados: {n}. Las casillas sin medir permanecen pendientes.": ["Informes importados: {n}. Las casillas sin medir permanecen pendientes.", "Imported reports: {n}. Unmeasured fields remain pending.", "已导入 {n} 份报告；尚未测量的项目保持待完成。"],
  "Faltan mediciones de 45°, 90° o recorridos para las cuatro placas.": ["Faltan mediciones de 45°, 90° o recorridos para las cuatro placas.", "45°, 90° or travel measurements are missing for the four boards.", "四块控制板的 45°、90° 或行程测量数据尚未齐全。"],
  "El informe supera 1 MB.": ["El informe supera 1 MB.", "The report exceeds 1 MB.", "报告大小超过 1 MB。"],
  "Pendiente": ["Pendiente", "Pending", "待完成"],
  "Demo": ["Demo", "Demo", "演示"],
  "Solo administrador": ["Solo administrador", "Administrator only", "仅管理员"],
  "Cuatro robots, una presentación.": ["Cuatro robots, una presentación.", "Four robots, one performance.", "四台机器人，一场演出。"],
  "Reversa y saludo por parejas": ["Reversa y saludo por parejas", "Reverse and greet in pairs", "后退并两两问好"],
  "Saludo al público": ["Saludo al público", "Greet the audience", "向观众问好"],
  "Cuatro solos con melodías distintas": ["Cuatro solos con melodías distintas", "Four solos with different melodies", "四段独奏，各有旋律"],
  "Relevo I · O · T · ♥ y final respiración": ["Relevo I · O · T · ♥ y final respiración", "I · O · T · ♥ relay and breathing finale", "I · O · T · ♥ 接力与呼吸灯收尾"],
  "Incluir movimiento calibrado": ["Incluir movimiento calibrado", "Include calibrated movement", "加入已校准的动作"],
  "Sin movimiento: luces, matrices y música. Con movimiento: reversa de 2 s, giros y regreso aproximado a la fila.": ["Sin movimiento: luces, matrices y música. Con movimiento: reversa de 2 s, giros y regreso aproximado a la fila.", "Without movement: lights, matrices and music. With movement: reverse for 2 s, turns and an approximate return to the row.", "静态模式：灯光、点阵和音乐。动作模式：后退 2 秒、转身并大致回到原位。"],
  "Introduce tiempos medidos para 90° a potencia 90/255, sobre el suelo de la demo. No hay medición automática de ángulo.": ["Introduce tiempos medidos para 90° a potencia 90/255, sobre el suelo de la demo. No hay medición automática de ángulo.", "Enter measured 90° turn times at power 90/255 on the demonstration floor. The robots do not measure their turning angle.", "请输入在演示场地以 90/255 功率实测的 90° 转向时间。机器人不会自动测量转向角度。"],
  "Izquierda 90° (ms)": ["Izquierda 90° (ms)", "Left 90° (ms)", "左转 90°（毫秒）"],
  "Derecha 90° (ms)": ["Derecha 90° (ms)", "Right 90° (ms)", "右转 90°（毫秒）"],
  "Coloca 1 · 2 · 3 · 4 de izquierda a derecha desde el público, mirando al frente, con espacio libre detrás. Mantén apagadas las unidades con ID duplicado.": ["Coloca 1 · 2 · 3 · 4 de izquierda a derecha desde el público, mirando al frente, con espacio libre detrás. Mantén apagadas las unidades con ID duplicado.", "Place 1 · 2 · 3 · 4 from left to right as seen by the audience, facing forward, with clear space behind. Keep units with duplicate IDs powered off.", "从观众视角按 1 · 2 · 3 · 4 从左到右排列，朝向观众，后方留出空间。相同 ID 的其他机器人须关机。"],
  "Iniciar demo": ["Iniciar demo", "Start demo", "开始演示"],
  "Detener demo": ["Detener demo", "Stop demo", "停止演示"],
  "STOP ALL u OK en cualquier mando detiene toda la demo. Para empezar, los cuatro robots deben estar actualizados, conectados y libres.": ["STOP ALL u OK en cualquier mando detiene toda la demo. Para empezar, los cuatro robots deben estar actualizados, conectados y libres.", "STOP ALL or OK on any IR remote stops the whole demo. All four robots must be updated, connected and available before starting.", "STOP ALL 或任意红外遥控器的 OK 键会停止整场演示。开始前四台机器人必须已更新、在线且未被占用。"],
  "En demo": ["En demo", "In demo", "演示中"],
  "Actualizar firmware": ["Actualizar firmware", "Update firmware", "更新固件"],
  "Lista": ["Lista", "Ready", "就绪"],
  "Actualiza el gateway para usar Demo.": ["Actualiza el gateway para usar Demo.", "Update the gateway to use Demo.", "请更新网关以使用演示。"],
  "Conecta los cuatro robots.": ["Conecta los cuatro robots.", "Connect all four robots.", "请连接四台机器人。"],
  "Actualiza los cuatro robots al firmware de Demo.": ["Actualiza los cuatro robots al firmware de Demo.", "Update all four robots to the Demo firmware.", "请将四台机器人更新为演示固件。"],
  "Libera y detén los cuatro robots antes de empezar.": ["Libera y detén los cuatro robots antes de empezar.", "Release and stop all four robots before starting.", "开始前请释放并停止四台机器人。"],
  "Faltan los tiempos medidos de giro.": ["Faltan los tiempos medidos de giro.", "Measured turn times are missing.", "尚未输入实测转向时间。"],
  "Coreografía con movimiento preparada.": ["Coreografía con movimiento preparada.", "Movement choreography is ready.", "动作编排已就绪。"],
  "Luces y música preparadas; las ruedas permanecen paradas.": ["Luces y música preparadas; las ruedas permanecen paradas.", "Lights and music are ready; the wheels remain stopped.", "灯光和音乐已就绪；车轮保持停止。"],
  "Demo en curso.": ["Demo en curso.", "Demo in progress.", "演示进行中。"],
  "Hay una demo en curso.": ["Hay una demo en curso.", "A demo is already running.", "已有演示正在运行。"],
  "Demo detenida.": ["Demo detenida.", "Demo stopped.", "演示已停止。"],
  "Demo detenida: se perdió la conexión del administrador.": ["Demo detenida: se perdió la conexión del administrador.", "Demo stopped: the administrator disconnected.", "演示已停止：管理员连接中断。"],
  "Demo detenida: un robot perdió la conexión.": ["Demo detenida: un robot perdió la conexión.", "Demo stopped: a robot disconnected.", "演示已停止：一台机器人连接中断。"],
  "Demo detenida desde el mando IR.": ["Demo detenida desde el mando IR.", "Demo stopped from the IR remote.", "演示已通过红外遥控停止。"],
  "Demo detenida por la protección de movimiento.": ["Demo detenida por la protección de movimiento.", "Demo stopped by the movement watchdog.", "运动保护已停止演示。"],
  "Demo detenida por un retraso de comunicación.": ["Demo detenida por un retraso de comunicación.", "Demo stopped due to a communication delay.", "通信延迟导致演示停止。"],
  "Demo detenida: no se pudo enviar una orden.": ["Demo detenida: no se pudo enviar una orden.", "Demo stopped: a command could not be sent.", "演示已停止：指令发送失败。"],
  "Los robots no confirmaron la parada inicial.": ["Los robots no confirmaron la parada inicial.", "The robots did not confirm the initial stop.", "机器人未确认初始停止。"],
  "Los robots están detenidos; el cierre visual no se confirmó.": ["Los robots están detenidos; el cierre visual no se confirmó.", "The robots are stopped; the visual finale was not confirmed.", "机器人已停止；视觉收尾尚未确认。"],
  "Reversa": ["Reversa", "Reversing", "后退"],
  "Giro por parejas": ["Giro por parejas", "Turning toward partners", "转向伙伴"],
  "Saludo por parejas": ["Saludo por parejas", "Greeting partners", "两两问好"],
  "Mirando al frente": ["Mirando al frente", "Facing forward", "转回前方"],
  "Solos I · O · T · ♥": ["Solos I · O · T · ♥", "I · O · T · ♥ solos", "I · O · T · ♥ 独舞"],
  "Regreso a la fila": ["Regreso a la fila", "Returning to the row", "回到队列"],
  "Relevo I · O · T · ♥": ["Relevo I · O · T · ♥", "I · O · T · ♥ relay", "I · O · T · ♥ 接力"],
  "Final respiración": ["Final respiración", "Breathing finale", "呼吸灯收尾"],
  "Demo terminada": ["Demo terminada", "Demo complete", "演示完成"],
  "Preparando robots": ["Preparando robots", "Preparing robots", "正在准备机器人"],
  "Deteniendo robots": ["Deteniendo robots", "Stopping robots", "正在停止机器人"],
  "Reproducir Thriller · Michael Jackson": ["Reproducir Thriller · Michael Jackson", "Play Thriller · Michael Jackson", "播放 Thriller · Michael Jackson"],
  "Incluida en el gateway. No necesitas subir el archivo.": ["Incluida en el gateway. No necesitas subir el archivo.", "Included on the gateway. No file upload needed.", "网关已内置，无需上传文件。"],
  "Preparando Thriller…": ["Preparando Thriller…", "Preparing Thriller…", "正在准备 Thriller…"],
  "No se pudo abrir la canción incluida.": ["No se pudo abrir la canción incluida.", "Could not open the included song.", "无法打开内置歌曲。"],

  "Tu música MIDI": ["Tu música MIDI", "Your MIDI music", "你的 MIDI 音乐"],
  "Una pista, una voz de buzzer. Máximo 5 min y 4096 notas.": ["Una pista, una voz de buzzer. Máximo 5 min y 4096 notas.", "One track, one buzzer voice. Up to 5 min and 4096 notes.", "单音蜂鸣器播放一条音轨，最多 5 分钟、4096 个音符。"],
  "Elegir archivo MIDI": ["Elegir archivo MIDI", "Choose MIDI file", "选择 MIDI 文件"],
  "Pista musical": ["Pista musical", "Music track", "音乐音轨"],
  "Cargar y reproducir": ["Cargar y reproducir", "Upload and play", "上传并播放"],
  "Detener música": ["Detener música", "Stop music", "停止音乐"],
  "Sesión cerrada por inactividad. Tu robot ya está libre.": ["Sesión cerrada por inactividad. Tu robot ya está libre.", "Session ended due to inactivity. Your robot is available now.", "操作超时，会话已结束。机器人已释放。"],
  "{notes} notas · {seconds} s": ["{notes} notas · {seconds} s", "{notes} notes · {seconds} s", "{notes} 个音符 · {seconds} 秒"],
  "Recortado al límite del robot": ["Recortado al límite del robot", "Trimmed to the robot limit", "已截取至机器人容量上限"],
  "Pista {n}": ["Pista {n}", "Track {n}", "音轨 {n}"],
  "Canal {n}": ["Canal {n}", "Channel {n}", "通道 {n}"],
  "El archivo MIDI supera 1 MB.": ["El archivo MIDI supera 1 MB.", "MIDI file exceeds 1 MB.", "MIDI 文件超过 1 MB。"],
  "MIDI no válido o no compatible. Usa formato 0/1 con tiempo PPQN.": ["MIDI no válido o no compatible. Usa formato 0/1 con tiempo PPQN.", "Invalid or unsupported MIDI. Use format 0/1 with PPQN timing.", "MIDI 无效或不受支持，请使用 PPQN 计时的 0/1 格式。"],
  "El MIDI no contiene notas melódicas.": ["El MIDI no contiene notas melódicas.", "This MIDI has no melodic notes.", "此 MIDI 没有旋律音符。"],
  "Carga MIDI cancelada.": ["Carga MIDI cancelada.", "MIDI upload cancelled.", "MIDI 上传已取消。"],
  "El robot no confirmó la carga MIDI.": ["El robot no confirmó la carga MIDI.", "The robot did not confirm the MIDI upload.", "机器人未确认 MIDI 上传。"],
  "Cargando música en el robot…": ["Cargando música en el robot…", "Uploading music to the robot…", "正在向机器人上传音乐…"],
  "Conservas el control del robot durante la reproducción.": ["Conservas el control del robot durante la reproducción.", "You keep control of the robot during playback.", "播放期间将保留你的控制权。"],
  "Música detenida.": ["Música detenida.", "Music stopped.", "音乐已停止。"],

  "Esperando posición estable": ["Esperando posición estable", "Waiting for a stable position", "等待云台稳定"],
  "Liberando…": ["Liberando…", "Releasing…", "正在释放…"],
  "El control se abrió en otra pestaña.": ["El control se abrió en otra pestaña.", "Control was opened in another tab.", "控制已在另一个标签页中打开。"],
  "BFCS · Control de flota": [
    "BFCS · Control de flota",
    "BFCS · Fleet Control",
    "BFCS · 机器人集群控制"
  ],
  "CONTROL DE FLOTA": [
    "CONTROL DE FLOTA",
    "FLEET CONTROL SYSTEM",
    "机器人集群控制系统"
  ],
  "Idioma": [
    "Idioma",
    "Language",
    "语言"
  ],
  "Cambiar a tema oscuro": [
    "Cambiar a tema oscuro",
    "Switch to dark theme",
    "切换至深色主题"
  ],
  "Cambiar a tema claro": [
    "Cambiar a tema claro",
    "Switch to light theme",
    "切换至浅色主题"
  ],
  "XJTLU — Escuela de Internet de las Cosas": [
    "XJTLU — Escuela de Internet de las Cosas",
    "XJTLU — School of Internet of Things",
    "西交利物浦大学物联网学院"
  ],
  "Conectando al gateway": [
    "Conectando al gateway",
    "Connecting to gateway",
    "正在连接网关"
  ],
  "Invitado": [
    "Invitado",
    "Guest",
    "访客"
  ],
  "VISTA PÚBLICA": [
    "VISTA PÚBLICA",
    "PUBLIC VIEW",
    "公开视图"
  ],
  "Salir del control": [
    "Salir del control",
    "Leave control",
    "退出控制"
  ],
  "Acceso a controles": [
    "Acceso a controles",
    "Control access",
    "控制权限"
  ],
  "ACCESO LOCAL": [
    "ACCESO LOCAL",
    "LOCAL ACCESS",
    "本地访问"
  ],
  "Explora la flota. Elige cómo participar.": [
    "Explora la flota. Elige cómo participar.",
    "Explore the fleet. Choose how to take part.",
    "查看机器人集群，选择你的参与方式。"
  ],
  "La supervisión está abierta. Para conducir, selecciona un operador habilitado.": [
    "La supervisión está abierta. Para conducir, selecciona un operador habilitado.",
    "Monitoring is open to everyone. Choose an enabled operator to drive.",
    "所有人均可查看状态。请选择已启用的操作员进行控制。"
  ],
  "Entrar como operador": [
    "Entrar como operador",
    "Join as operator",
    "以操作员身份进入"
  ],
  "Administrador": [
    "Administrador",
    "Administrator",
    "管理员"
  ],
  "ADMINISTRACIÓN": [
    "ADMINISTRACIÓN",
    "ADMINISTRATION",
    "管理"
  ],
  "ACCESO DE OPERADOR": [
    "ACCESO DE OPERADOR",
    "OPERATOR ACCESS",
    "操作员访问"
  ],
  "Cerrar acceso": [
    "Cerrar acceso",
    "Close access dialog",
    "关闭登录窗口"
  ],
  "Elige tu operador": [
    "Elige tu operador",
    "Choose your operator",
    "选择操作员"
  ],
  "Elige tu operador.": [
    "Elige tu operador.",
    "Choose your operator.",
    "选择你的操作员账号。"
  ],
  "Sin contraseña. El administrador habilita el acceso.": [
    "Sin contraseña. El administrador habilita el acceso.",
    "No password. Access is enabled by the administrator.",
    "无需密码，由管理员启用访问权限。"
  ],
  "Cuenta": [
    "Cuenta",
    "Account",
    "账号"
  ],
  "Contraseña de administrador": [
    "Contraseña de administrador",
    "Administrator password",
    "管理员密码"
  ],
  "Activar controles": [
    "Activar controles",
    "Enable controls",
    "启用控制"
  ],
  "Activar controles →": [
    "Activar controles →",
    "Enable controls →",
    "启用控制 →"
  ],
  "Siempre puedes seguir viendo la flota sin iniciar sesión.": [
    "Siempre puedes seguir viendo la flota sin iniciar sesión.",
    "You can always view the fleet without signing in.",
    "无需登录也可以随时查看集群状态。"
  ],
  "CENTRO DE OPERACIONES": [
    "CENTRO DE OPERACIONES",
    "OPERATIONS CENTER",
    "运行中心"
  ],
  "Estado de la flota": [
    "Estado de la flota",
    "Fleet overview",
    "集群概览"
  ],
  "Supervisión en tiempo real · control independiente por robot.": [
    "Supervisión en tiempo real · control independiente por robot.",
    "Live monitoring · independent control of each robot.",
    "实时监控 · 每台机器人独立控制。"
  ],
  "{n} / 4 online": [
    "{n} / 4 online",
    "{n} / 4 online",
    "{n} / 4 在线"
  ],
  "■ STOP ALL": [
    "■ STOP ALL",
    "■ STOP ALL",
    "■ 全部停止"
  ],
  "Resumen de flota": [
    "Resumen de flota",
    "Fleet summary",
    "集群摘要"
  ],
  "Disponibilidad": [
    "Disponibilidad",
    "Availability",
    "在线状态"
  ],
  "Robots conectados": [
    "Robots conectados",
    "Robots online",
    "在线机器人"
  ],
  "En operación": [
    "En operación",
    "In operation",
    "运行中"
  ],
  "Asignaciones activas": [
    "Asignaciones activas",
    "Active assignments",
    "当前分配"
  ],
  "Acceso": [
    "Acceso",
    "Access",
    "访问模式"
  ],
  "Público": [
    "Público",
    "Public",
    "公开"
  ],
  "Supervisión sin contraseña": [
    "Supervisión sin contraseña",
    "Password-free monitoring",
    "无需密码即可查看"
  ],
  "Red local": [
    "Red local",
    "Local network",
    "本地网络"
  ],
  "Sin conexión a Internet": [
    "Sin conexión a Internet",
    "No Internet required",
    "无需互联网"
  ],
  "Robots": [
    "Robots",
    "Robots",
    "机器人"
  ],
  "Comunicación saludable": [
    "Comunicación saludable",
    "Healthy connection",
    "通信正常"
  ],
  "Sin confirmar": [
    "Sin confirmar",
    "Unconfirmed",
    "待确认"
  ],
  "STOP requiere confirmación del robot": [
    "STOP requiere confirmación del robot",
    "STOP requires robot confirmation",
    "停止指令需要机器人确认"
  ],
  "CONTROL MANUAL": [
    "CONTROL MANUAL",
    "MANUAL CONTROL",
    "手动控制"
  ],
  "SIN ASIGNACIÓN": [
    "SIN ASIGNACIÓN",
    "UNASSIGNED",
    "未分配"
  ],
  "SOLO LECTURA": [
    "SOLO LECTURA",
    "VIEW ONLY",
    "仅查看"
  ],
  "CONTROL ACTIVO": [
    "CONTROL ACTIVO",
    "CONTROL ACTIVE",
    "控制已启用"
  ],
  "Selecciona un robot": [
    "Selecciona un robot",
    "Select a robot",
    "选择机器人"
  ],
  "Solicita el control desde su tarjeta.": [
    "Solicita el control desde su tarjeta.",
    "Request control from its card.",
    "在机器人卡片上申请控制。"
  ],
  "Velocidad": [
    "Velocidad",
    "Speed",
    "速度"
  ],
  "Avanzar": [
    "Avanzar",
    "Forward",
    "前进"
  ],
  "Retroceder": [
    "Retroceder",
    "Backward",
    "后退"
  ],
  "Girar a la izquierda": [
    "Girar a la izquierda",
    "Turn left",
    "左转"
  ],
  "Girar a la derecha": [
    "Girar a la derecha",
    "Turn right",
    "右转"
  ],
  "Detener robot": [
    "Detener robot",
    "Stop robot",
    "停止机器人"
  ],
  "STOP": [
    "STOP",
    "STOP",
    "停止"
  ],
  "Mantén pulsado para mover.": [
    "Mantén pulsado para mover.",
    "Press and hold to move.",
    "按住按钮移动。"
  ],
  "Al soltar, el robot se detiene.": [
    "Al soltar, el robot se detiene.",
    "Release to stop the robot.",
    "松开即停止。"
  ],
  "Rutinas": [
    "Rutinas",
    "Routines",
    "预设动作"
  ],
  "Originales del robot": [
    "Originales del robot",
    "Original robot routines",
    "机器人原有动作"
  ],
  "Saludo y presentación": [
    "Saludo y presentación",
    "Greeting and introduction",
    "问候与展示"
  ],
  "Giros en ambos sentidos": [
    "Giros en ambos sentidos",
    "Turns in both directions",
    "双向旋转"
  ],
  "Secuencia de movimiento": [
    "Secuencia de movimiento",
    "Movement sequence",
    "组合动作"
  ],
  "Liberar robot": [
    "Liberar robot",
    "Release robot",
    "释放机器人"
  ],
  "Administración": [
    "Administración",
    "Administration",
    "管理"
  ],
  "SUPERVISIÓN DE LA FLOTA": [
    "SUPERVISIÓN DE LA FLOTA",
    "FLEET SUPERVISION",
    "集群监控"
  ],
  "Sesiones y propiedad": [
    "Sesiones y propiedad",
    "Sessions and ownership",
    "会话与控制归属"
  ],
  "{n} sesiones": [
    "{n} sesiones",
    "{n} sessions",
    "{n} 个会话"
  ],
  "Usuario": [
    "Usuario",
    "User",
    "用户"
  ],
  "Estado / heartbeat": [
    "Estado / heartbeat",
    "Status / heartbeat",
    "状态 / 心跳"
  ],
  "Robot": [
    "Robot",
    "Robot",
    "机器人"
  ],
  "Sesión": [
    "Sesión",
    "Session",
    "会话"
  ],
  "Asignar": [
    "Asignar",
    "Assign",
    "分配"
  ],
  "Libera una asignación antes de transferirla a otro operador.": [
    "Libera una asignación antes de transferirla a otro operador.",
    "Release an assignment before transferring it to another operator.",
    "转交给其他操作员前，请先释放当前分配。"
  ],
  "Salud del gateway": [
    "Salud del gateway",
    "Gateway health",
    "网关状态"
  ],
  "Registrar mediciones": [
    "Registrar mediciones",
    "Record measurements",
    "记录测量数据"
  ],
  "Descargar informe": [
    "Descargar informe",
    "Download report",
    "下载报告"
  ],
  "Sin campaña de medición. Las lecturas aparecen al conectar el gateway.": [
    "Sin campaña de medición. Las lecturas aparecen al conectar el gateway.",
    "No recording yet. Readings appear when the gateway connects.",
    "尚未开始记录。连接网关后显示实时数据。"
  ],
  "Acceso de operadores": [
    "Acceso de operadores",
    "Operator access",
    "操作员权限"
  ],
  "SIN CONTRASEÑA": [
    "SIN CONTRASEÑA",
    "NO PASSWORD",
    "无需密码"
  ],
  "Bloquear un operador cierra su sesión y detiene su robot.": [
    "Bloquear un operador cierra su sesión y detiene su robot.",
    "Blocking an operator ends their session and stops their robot.",
    "禁用操作员将结束其会话并停止其机器人。"
  ],
  "Registro de eventos": [
    "Registro de eventos",
    "Event log",
    "事件日志"
  ],
  "Últimos 12": [
    "Últimos 12",
    "Latest 12",
    "最近 12 条"
  ],
  "BFCS · CONTROL LOCAL DE ROBÓTICA": [
    "BFCS · CONTROL LOCAL DE ROBÓTICA",
    "BFCS · LOCAL ROBOTICS CONTROL",
    "BFCS · 本地机器人控制"
  ],
  "Esperando telemetría": [
    "Esperando telemetría",
    "Waiting for telemetry",
    "等待遥测数据"
  ],
  "Tu próximo robot": [
    "Tu próximo robot",
    "Your next robot",
    "选择你的机器人"
  ],
  "Asignación exclusiva. Tú tienes el control.": [
    "Asignación exclusiva. Tú tienes el control.",
    "Exclusively assigned. You are in control.",
    "已独占分配，由你控制。"
  ],
  "Solicita un robot disponible desde su tarjeta.": [
    "Solicita un robot disponible desde su tarjeta.",
    "Request an available robot from its card.",
    "在卡片上申请一台空闲机器人。"
  ],
  "Entra como operador para activar estos controles.": [
    "Entra como operador para activar estos controles.",
    "Join as an operator to enable these controls.",
    "以操作员身份进入后即可启用控制。"
  ],
  "Todo el laboratorio, a tu alcance.": [
    "Todo el laboratorio, a tu alcance.",
    "The whole lab, at your fingertips.",
    "整个实验室，尽在掌握。"
  ],
  "Hola, {user}. Este es tu espacio.": [
    "Hola, {user}. Este es tu espacio.",
    "Hello, {user}. This is your workspace.",
    "你好，{user}。欢迎来到你的工作区。"
  ],
  "Supervisa las sesiones, asigna robots y habilita operadores.": [
    "Supervisa las sesiones, asigna robots y habilita operadores.",
    "Monitor sessions, assign robots and enable operators.",
    "查看会话、分配机器人并管理操作员权限。"
  ],
  "Elige un robot libre para comenzar. Tu acceso lo gestiona el administrador.": [
    "Elige un robot libre para comenzar. Tu acceso lo gestiona el administrador.",
    "Choose an available robot to begin. Your access is managed by the administrator.",
    "选择一台空闲机器人开始操作。访问权限由管理员管理。"
  ],
  "Admin": [
    "Admin",
    "Admin",
    "管理员"
  ],
  "Operador": [
    "Operador",
    "Operator",
    "操作员"
  ],
  "Controles según tu rol": [
    "Controles según tu rol",
    "Controls for your role",
    "按角色开放控制"
  ],
  "Supervisión en vivo": [
    "Supervisión en vivo",
    "Live monitoring",
    "实时监控"
  ],
  "Sin conexión al gateway": [
    "Sin conexión al gateway",
    "Gateway disconnected",
    "网关未连接"
  ],
  "Operador {n}": [
    "Operador {n}",
    "Operator {n}",
    "操作员 {n}"
  ],
  " · bloqueado": [
    " · bloqueado",
    " · blocked",
    " · 已禁用"
  ],
  " · conectado": [
    " · conectado",
    " · connected",
    " · 已连接"
  ],
  "Gestiona tu laboratorio.": [
    "Gestiona tu laboratorio.",
    "Manage your laboratory.",
    "管理你的实验室。"
  ],
  "Solo el administrador necesita contraseña.": [
    "Solo el administrador necesita contraseña.",
    "Only the administrator needs a password.",
    "只有管理员需要密码。"
  ],
  "Acceso directo, sin contraseña. El administrador decide quién puede conducir.": [
    "Acceso directo, sin contraseña. El administrador decide quién puede conducir.",
    "Direct access, no password. The administrator decides who can drive.",
    "直接进入，无需密码。管理员决定谁可以控制机器人。"
  ],
  "Entrar como administrador →": [
    "Entrar como administrador →",
    "Sign in as administrator →",
    "管理员登录 →"
  ],
  "Tu sesión terminó o el operador fue bloqueado.": [
    "Tu sesión terminó o el operador fue bloqueado.",
    "Your session ended or the operator was blocked.",
    "你的会话已结束，或操作员已被禁用。"
  ],
  "Activando controles…": [
    "Activando controles…",
    "Enabling controls…",
    "正在启用控制…"
  ],
  "Control conectado": [
    "Control conectado",
    "Control connected",
    "控制连接正常"
  ],
  "Conexión interrumpida": [
    "Conexión interrumpida",
    "Connection interrupted",
    "连接已中断"
  ],
  "Parada solicitada. Esperando confirmación del robot.": [
    "Parada solicitada. Esperando confirmación del robot.",
    "Stop requested. Waiting for robot confirmation.",
    "已请求停止，正在等待机器人确认。"
  ],
  "Actualizado {time} · Red local": [
    "Actualizado {time} · Red local",
    "Updated {time} · Local network",
    "更新于 {time} · 本地网络"
  ],
  "Entrar para controlar ↗": [
    "Entrar para controlar ↗",
    "Sign in to control ↗",
    "进入控制 ↗"
  ],
  "Liberar control": [
    "Liberar control",
    "Release control",
    "释放控制"
  ],
  "Revocar control": [
    "Revocar control",
    "Revoke control",
    "撤销控制"
  ],
  "Asignado": [
    "Asignado",
    "Assigned",
    "已分配"
  ],
  "Solicitar control ↗": [
    "Solicitar control ↗",
    "Request control ↗",
    "申请控制 ↗"
  ],
  "UNIDAD {n}": [
    "UNIDAD {n}",
    "UNIT {n}",
    "设备 {n}"
  ],
  "Disponible en red": [
    "Disponible en red",
    "Online",
    "在线"
  ],
  "Confirmando": [
    "Confirmando",
    "Confirming",
    "确认中"
  ],
  "Desconectado": [
    "Desconectado",
    "Disconnected",
    "已断开"
  ],
  "Sin asignar": [
    "Sin asignar",
    "Unassigned",
    "未分配"
  ],
  "Estado / rutina": [
    "Estado / rutina",
    "State / routine",
    "状态 / 动作"
  ],
  "Último contacto": [
    "Último contacto",
    "Last contact",
    "最后通信"
  ],
  "ACK de comando": [
    "ACK de comando",
    "Command ACK",
    "指令确认"
  ],
  "ASIGNADO A TI": [
    "ASIGNADO A TI",
    "ASSIGNED TO YOU",
    "已分配给你"
  ],
  "EN OPERACIÓN": [
    "EN OPERACIÓN",
    "IN OPERATION",
    "运行中"
  ],
  "CONTROL EXCLUSIVO": [
    "CONTROL EXCLUSIVO",
    "EXCLUSIVE CONTROL",
    "独占控制"
  ],
  "Estaciones": [
    "Estaciones",
    "Stations",
    "联网设备"
  ],
  "Heap libre": [
    "Heap libre",
    "Free heap",
    "可用堆内存"
  ],
  "RTT WebSocket": [
    "RTT WebSocket",
    "WebSocket RTT",
    "WebSocket 往返时间"
  ],
  "Stack router": [
    "Stack router",
    "Router stack",
    "路由任务栈"
  ],
  "Loop máximo": [
    "Loop máximo",
    "Maximum loop",
    "最长循环"
  ],
  "ACK sin confirmar": [
    "ACK sin confirmar",
    "Unconfirmed ACKs",
    "未确认指令"
  ],
  "{n} conectadas": [
    "{n} conectadas",
    "{n} connected",
    "{n} 个已连接"
  ],
  "Conectado": [
    "Conectado",
    "Connected",
    "已连接"
  ],
  "Heartbeat {ms} ms · {min} min de sesión": [
    "Heartbeat {ms} ms · {min} min de sesión",
    "Heartbeat {ms} ms · {min} min left",
    "心跳 {ms} ms · 会话剩余 {min} 分钟"
  ],
  "Habilitado para conducir": [
    "Habilitado para conducir",
    "Enabled to drive",
    "允许控制"
  ],
  "Bloqueado · solo supervisión": [
    "Bloqueado · solo supervisión",
    "Blocked · monitoring only",
    "已禁用 · 仅可查看"
  ],
  "Habilitar {user}": [
    "Habilitar {user}",
    "Enable {user}",
    "启用 {user}"
  ],
  "{n} muestras · {min} min": [
    "{n} muestras · {min} min",
    "{n} samples · {min} min",
    "{n} 条数据 · {min} 分钟"
  ],
  "Registro completo": [
    "Registro completo",
    "Recording complete",
    "记录完成"
  ],
  "Detener registro": [
    "Detener registro",
    "Stop recording",
    "停止记录"
  ],
  "Operador habilitado.": [
    "Operador habilitado.",
    "Operator enabled.",
    "操作员已启用。"
  ],
  "Operador bloqueado. Sesión cerrada y parada solicitada.": [
    "Operador bloqueado. Sesión cerrada y parada solicitada.",
    "Operator blocked. Session ended and stop requested.",
    "操作员已禁用，会话已结束并已请求停止。"
  ],
  "Inicia un registro para recoger mediciones.": [
    "Inicia un registro para recoger mediciones.",
    "Start a recording to collect measurements.",
    "请开始记录以采集测量数据。"
  ],
  "El ACK es ida y vuelta, no latencia física. Los huecos de secuencia no miden pérdida exacta. Consulta el origen de cada muestra.": [
    "El ACK es ida y vuelta, no latencia física. Los huecos de secuencia no miden pérdida exacta. Consulta el origen de cada muestra.",
    "ACK is round trip, not physical wheel latency. Sequence gaps are not exact packet loss. Check each sample source.",
    "ACK 表示往返时间，而非车轮实际响应延迟。序号间隔不等于精确丢包率。请核对每条数据的来源。"
  ],
  "Respuesta no válida del gateway.": [
    "Respuesta no válida del gateway.",
    "Invalid gateway response.",
    "网关响应无效。"
  ],
  "No se pudo conectar.": [
    "No se pudo conectar.",
    "Could not connect.",
    "无法连接。"
  ],
  "El gateway no respondió a tiempo. Comprueba su conexión e inténtalo de nuevo.": [
    "El gateway no respondió a tiempo. Comprueba su conexión e inténtalo de nuevo.",
    "The gateway did not respond in time. Check its connection and try again.",
    "网关响应超时。请检查连接后重试。"
  ],
  "Se perdió la conexión. Vuelve a la red BeetleBot-Fleet.": [
    "Se perdió la conexión. Vuelve a la red BeetleBot-Fleet.",
    "Connection lost. Reconnect to BeetleBot-Fleet.",
    "连接已断开，请重新连接 BeetleBot-Fleet。"
  ],
  "Este robot ya tiene un operador.": [
    "Este robot ya tiene un operador.",
    "This robot already has an operator.",
    "该机器人已有操作员。"
  ],
  "Robot sin comunicación confirmada.": [
    "Robot sin comunicación confirmada.",
    "Robot communication is not confirmed.",
    "尚未确认机器人通信状态。"
  ],
  "No tienes el control de ese robot.": [
    "No tienes el control de ese robot.",
    "You do not own this robot.",
    "你没有该机器人的控制权。"
  ],
  "Tu sesión ha terminado.": [
    "Tu sesión ha terminado.",
    "Your session has ended.",
    "你的会话已结束。"
  ],
  "Contraseña de administrador incorrecta.": [
    "Contraseña de administrador incorrecta.",
    "Incorrect administrator password.",
    "管理员密码错误。"
  ],
  "Demasiados intentos. Espera un minuto.": [
    "Demasiados intentos. Espera un minuto.",
    "Too many attempts. Wait one minute.",
    "尝试次数过多，请等待一分钟。"
  ],
  "El acceso está ocupado. Inténtalo de nuevo.": [
    "El acceso está ocupado. Inténtalo de nuevo.",
    "Access is busy. Try again.",
    "系统忙，请重试。"
  ],
  "Esta acción requiere al administrador.": [
    "Esta acción requiere al administrador.",
    "This action requires the administrator.",
    "此操作需要管理员权限。"
  ],
  "Libera tu robot antes de solicitar otro.": [
    "Libera tu robot antes de solicitar otro.",
    "Release your robot before requesting another.",
    "请先释放当前机器人，再申请其他机器人。"
  ],
  "Orden caducada; comprueba la conexión.": [
    "Orden caducada; comprueba la conexión.",
    "Command expired; check the connection.",
    "指令已过期，请检查连接。"
  ],
  "Se rechazó una orden repetida.": [
    "Se rechazó una orden repetida.",
    "A replayed command was rejected.",
    "重复指令已被拒绝。"
  ],
  "No se pudo guardar el acceso.": [
    "No se pudo guardar el acceso.",
    "Could not save access settings.",
    "无法保存访问设置。"
  ],
  "El administrador ha bloqueado este operador. Puedes seguir viendo la flota.": [
    "El administrador ha bloqueado este operador. Puedes seguir viendo la flota.",
    "The administrator blocked this operator. You can still view the fleet.",
    "管理员已禁用此操作员，你仍可查看集群状态。"
  ],
  "Ese operador ya está conectado. Elige otro disponible.": [
    "Ese operador ya está conectado. Elige otro disponible.",
    "This operator is already connected. Choose another available one.",
    "此操作员已连接，请选择其他空闲账号。"
  ],
  "Abre el panel desde http://192.168.4.1.": [
    "Abre el panel desde http://192.168.4.1.",
    "Open the dashboard at http://192.168.4.1.",
    "请通过 http://192.168.4.1 打开控制台。"
  ],
  "La solicitud no tiene un formato válido.": [
    "La solicitud no tiene un formato válido.",
    "The request format is invalid.",
    "请求格式无效。"
  ],
  "No se pudo leer la solicitud.": [
    "No se pudo leer la solicitud.",
    "Could not read the request.",
    "无法读取请求。"
  ],
  "Introduce una contraseña de administrador válida.": [
    "Introduce una contraseña de administrador válida.",
    "Enter a valid administrator password.",
    "请输入有效的管理员密码。"
  ],
  "El cambio de acceso no es válido.": [
    "El cambio de acceso no es válido.",
    "Invalid access update.",
    "访问权限更改无效。"
  ],
  "Entra como operador o administrador para controlar.": [
    "Entra como operador o administrador para controlar.",
    "Sign in as an operator or administrator to control.",
    "请以操作员或管理员身份进入后再进行控制。"
  ],
  "Robot no válido.": [
    "Robot no válido.",
    "Invalid robot.",
    "机器人无效。"
  ],
  "Orden no válida.": [
    "Orden no válida.",
    "Invalid command.",
    "指令无效。"
  ],
  "Movimiento no válido.": [
    "Movimiento no válido.",
    "Invalid movement.",
    "移动指令无效。"
  ],
  "El robot no admite esa rutina.": [
    "El robot no admite esa rutina.",
    "This routine is not supported by the robot.",
    "机器人不支持该动作。"
  ],
  "No se pudo enviar la orden al robot.": [
    "No se pudo enviar la orden al robot.",
    "Could not send the command to the robot.",
    "无法向机器人发送指令。"
  ],
  "El gateway está ocupado. Espera un momento.": [
    "El gateway está ocupado. Espera un momento.",
    "The gateway is busy. Please wait.",
    "网关正忙，请稍候。"
  ],
  "FORWARD": [
    "FORWARD",
    "FORWARD",
    "前进"
  ],
  "BACKWARD": [
    "BACKWARD",
    "BACKWARD",
    "后退"
  ],
  "LEFT": [
    "LEFT",
    "LEFT",
    "左转"
  ],
  "RIGHT": [
    "RIGHT",
    "RIGHT",
    "右转"
  ],
  "ROUTINE": [
    "ROUTINE",
    "ROUTINE",
    "预设动作"
  ],
  "UNKNOWN": [
    "UNKNOWN",
    "UNKNOWN",
    "未知"
  ],
  "Robot registration pending fresh epoch telemetry": [
    "Registro del robot pendiente de telemetría nueva.",
    "Robot registration awaiting fresh telemetry.",
    "机器人注册正在等待新的遥测数据。"
  ],
  "Command ACK timeout; stopped/released robot": [
    "Confirmación de orden vencida; robot detenido y liberado.",
    "Command ACK timed out; robot stopped and released.",
    "指令确认超时，机器人已停止并释放。"
  ],
  "Gateway ready; AP limit read back as 10 (not load tested)": [
    "Gateway listo; límite configurado: 10 estaciones. Prueba de carga pendiente.",
    "Gateway ready; configured limit: 10 stations. Load test pending.",
    "网关已就绪，配置上限为 10 台设备，负载测试待完成。"
  ],
  "Login accepted; previous account session revoked": [
    "Acceso aceptado; sesión anterior de la cuenta cerrada.",
    "Access accepted; previous account session ended.",
    "访问已接受，账号的旧会话已结束。"
  ],
  "Operator unblocked; session reset": [
    "Operador habilitado; sesión reiniciada.",
    "Operator enabled; session reset.",
    "操作员已启用，会话已重置。"
  ],
  "Operator blocked; robot stopped and released": [
    "Operador bloqueado; robot detenido y liberado.",
    "Operator blocked; robot stopped and released.",
    "操作员已禁用，机器人已停止并释放。"
  ],
  "Administrator requested STOP ALL": [
    "El administrador solicitó detener todos los robots.",
    "Administrator requested STOP ALL.",
    "管理员已请求停止所有机器人。"
  ],
  "Exclusive robot ownership assigned": [
    "Control exclusivo del robot asignado.",
    "Exclusive robot control assigned.",
    "已分配机器人独占控制权。"
  ],
  "Robot ownership released": [
    "Control del robot liberado.",
    "Robot control released.",
    "机器人控制权已释放。"
  ],
  "SYNTHETIC UI fixture - no physical robots or gateway": [
    "Datos simulados para revisar la interfaz.",
    "Synthetic data for UI review.",
    "用于界面检查的模拟数据。"
  ]
};

messages.GREETING=['SALUDAR','GREET','打招呼'];messages.SPIN=['GIRAR','SPIN','旋转'];messages.DANCE=['BAILAR','DANCE','跳舞'];
messages.FORWARD=['AVANZAR','FORWARD','前进'];messages.BACKWARD=['RETROCEDER','BACKWARD','后退'];messages.LEFT=['IZQUIERDA','LEFT','左转'];messages.RIGHT=['DERECHA','RIGHT','右转'];messages.ROUTINE=['RUTINA','ROUTINE','预设动作'];messages.UNKNOWN=['DESCONOCIDO','UNKNOWN','未知'];
Object.assign(messages,{"Preparando tu mando…": ["Preparando tu mando…", "Preparing your controller…", "正在准备遥控器…"], "Reintentar": ["Reintentar", "Try again", "重试"], "Acceso de administrador": ["Acceso de administrador", "Administrator access", "管理员入口"], "Acceso de operador": ["Acceso de operador", "Operator access", "操作员入口"], "ELIGE TU ROBOT": ["ELIGE TU ROBOT", "CHOOSE YOUR ROBOT", "选择你的机器人"], "Tu próxima aventura.": ["Tu próxima aventura.", "Your next adventure.", "开启下一次探索。"], "Selector de robot": ["Selector de robot", "Robot selector", "机器人选择器"], "Robot anterior": ["Robot anterior", "Previous robot", "上一个机器人"], "Siguiente robot": ["Siguiente robot", "Next robot", "下一个机器人"], "Desbloquear robot": ["Desbloquear robot", "Unlock robot", "解锁机器人"], "Desbloquear mando": ["Desbloquear mando", "Unlock controller", "解锁遥控器"], "Bloquear mando": ["Bloquear mando", "Lock controller", "锁定遥控器"], "Joystick: arrastra para conducir": ["Joystick: arrastra para conducir", "Joystick: drag to drive", "摇杆：拖动以驾驶"], "Más lejos del centro, más rápido.": ["Más lejos del centro, más rápido.", "Further from the center, faster.", "离中心越远，速度越快。"], "Detener": ["Detener", "Stop", "停止"], "DESBLOQUEADO": ["DESBLOQUEADO", "UNLOCKED", "已解锁"], "BLOQUEADO": ["BLOQUEADO", "LOCKED", "已锁定"], "EN USO": ["EN USO", "IN USE", "使用中"], "VISTA PREVIA": ["VISTA PREVIA", "PREVIEW", "预览"], "Entra para desbloquear tu robot.": ["Entra para desbloquear tu robot.", "Sign in to unlock your robot.", "登录后解锁你的机器人。"], "Tu reserva se mantiene. Desbloquea para conducir.": ["Tu reserva se mantiene. Desbloquea para conducir.", "Still reserved for you. Unlock to drive.", "仍为你保留。解锁后即可驾驶。"], "Arrastra para mover. Suelta para parar.": ["Arrastra para mover. Suelta para parar.", "Drag to move. Release to stop.", "拖动以移动，松开即停止。"], "Solo el administrador puede liberar esta reserva.": ["Solo el administrador puede liberar esta reserva.", "Only the administrator can release this reservation.", "仅管理员可解除此预留。"], "Tu robot está reservado en otra tarjeta.": ["Tu robot está reservado en otra tarjeta.", "Your robot is reserved on another card.", "你的机器人已在另一张卡片中预留。"], "Desbloquea un robot libre para comenzar.": ["Desbloquea un robot libre para comenzar.", "Unlock an available robot to begin.", "解锁一台空闲机器人即可开始。"], "Libre": ["Libre", "Available", "空闲"], "Bloqueado": ["Bloqueado", "Locked", "已锁定"], "Desbloqueado": ["Desbloqueado", "Unlocked", "已解锁"], "En uso": ["En uso", "In use", "使用中"], "Sin conexión": ["Sin conexión", "Offline", "离线"], "Tu robot": ["Tu robot", "Your robot", "你的机器人"], "Reservado": ["Reservado", "Reserved", "已预留"], "Listo para explorar": ["Listo para explorar", "Ready to explore", "准备好探索"], "Reservado para ti": ["Reservado para ti", "Reserved for you", "已为你预留"], "El administrador puede liberarlo.": ["El administrador puede liberarlo.", "The administrator can release it.", "管理员可解除预留。"], "Desliza para elegir": ["Desliza para elegir", "Swipe to choose", "滑动选择"], "Elegir {robot}": ["Elegir {robot}", "Choose {robot}", "选择 {robot}"], "Conéctate a BeetleBot-Fleet para comenzar.": ["Conéctate a BeetleBot-Fleet para comenzar.", "Connect to BeetleBot-Fleet to begin.", "连接 BeetleBot-Fleet 即可开始。"], "Desbloquea el mando para conducir.": ["Desbloquea el mando para conducir.", "Unlock the controller to drive.", "解锁遥控器后即可驾驶。"], "Este robot necesita el firmware del joystick.": ["Este robot necesita el firmware del joystick.", "This robot needs the joystick firmware.", "此机器人需要更新摇杆固件。"], "DRIVE": ["DRIVE", "DRIVING", "行驶中"]});
messages["Enciende el robot para conectar."]=["Enciende el robot para conectar.", "Turn on the robot to connect.", "开启机器人以连接。"];
Object.assign(messages,{"TU ROBOT": ["TU ROBOT", "YOUR ROBOT", "你的机器人"], "Funciones del robot": ["Funciones del robot", "Robot functions", "机器人功能"], "Mando": ["Mando", "Controller", "遥控器"], "Automático": ["Automático", "Automatic", "自动模式"], "Personalizar": ["Personalizar", "Customize", "个性设置"], "Sensores": ["Sensores", "Sensors", "传感器"], "Navegar": ["Navegar", "Navigate", "进入控制"], "Navegar a {robot}": ["Navegar a {robot}", "Navigate to {robot}", "进入 {robot} 的控制界面"], "Actualiza el firmware del robot para usar estas funciones.": ["Actualiza el firmware del robot para usar estas funciones.", "Update the robot firmware to use these functions.", "更新机器人固件后即可使用这些功能。"], "Elige cómo explorar": ["Elige cómo explorar", "Choose how to explore", "选择探索方式"], "Activa un modo. Detener vuelve al mando manual.": ["Activa un modo. Detener vuelve al mando manual.", "Start a mode. Stop returns to manual control.", "启动一个模式。按停止可返回手动控制。"], "Seguir línea": ["Seguir línea", "Follow line", "巡线"], "Recorre una pista negra.": ["Recorre una pista negra.", "Follow a black track.", "沿黑色轨迹行驶。"], "Evitar obstáculos": ["Evitar obstáculos", "Avoid obstacles", "避障"], "Explora buscando un camino libre.": ["Explora buscando un camino libre.", "Look for a clear path.", "探索并寻找畅通的路线。"], "Seguir un objeto": ["Seguir un objeto", "Follow an object", "跟随物体"], "Mantiene distancia con lo que tiene delante.": ["Mantiene distancia con lo que tiene delante.", "Keep a distance from the object ahead.", "与前方物体保持距离。"], "Seguir la luz": ["Seguir la luz", "Follow light", "追光"], "Se orienta hacia una luz intensa.": ["Se orienta hacia una luz intensa.", "Turn toward a bright light.", "朝向较强的光源。"], "Velocidad del modo": ["Velocidad del modo", "Mode speed", "模式速度"], "Sensibilidad a la luz": ["Sensibilidad a la luz", "Light sensitivity", "光线灵敏度"], "Ajusta la luz mirando las lecturas de Sensores.": ["Ajusta la luz mirando las lecturas de Sensores.", "Adjust using the light readings in Sensors.", "请参考传感器页面中的光线读数进行调整。"], "Dale personalidad": ["Dale personalidad", "Make it your own", "让它独具个性"], "Luces RGB": ["Luces RGB", "RGB lights", "RGB 灯光"], "Color": ["Color", "Color", "颜色"], "Aplicar color": ["Aplicar color", "Apply color", "应用颜色"], "Arcoíris": ["Arcoíris", "Rainbow", "彩虹"], "Luces en secuencia": ["Luces en secuencia", "Light chase", "流水灯"], "Parpadeo": ["Parpadeo", "Blink", "闪烁"], "Apagar luces": ["Apagar luces", "Lights off", "关闭灯光"], "Sonidos": ["Sonidos", "Sounds", "声音"], "Nota musical": ["Nota musical", "Musical note", "音符"], "Tocar nota": ["Tocar nota", "Play note", "播放音符"], "Melodía": ["Melodía", "Melody", "旋律"], "Silenciar": ["Silenciar", "Mute", "静音"], "Cabeza del robot": ["Cabeza del robot", "Robot head", "机器人头部"], "Ángulo": ["Ángulo", "Angle", "角度"], "Centrar cabeza": ["Centrar cabeza", "Center head", "头部居中"], "Pantalla 8 × 8": ["Pantalla 8 × 8", "8 × 8 display", "8 × 8 点阵屏"], "Símbolo I": ["Símbolo I", "Symbol I", "字母 I"], "Símbolo O": ["Símbolo O", "Symbol O", "字母 O"], "Símbolo T": ["Símbolo T", "Symbol T", "字母 T"], "Corazón": ["Corazón", "Heart", "爱心"], "Diseña tu imagen de 8 por 8": ["Diseña tu imagen de 8 por 8", "Design your 8 by 8 image", "设计你的 8 × 8 图案"], "Mostrar diseño": ["Mostrar diseño", "Show design", "显示图案"], "Limpiar diseño": ["Limpiar diseño", "Clear design", "清空设计"], "Brillo de pantalla": ["Brillo de pantalla", "Display brightness", "屏幕亮度"], "Más escenas": ["Más escenas", "More scenes", "更多场景"], "Ola de robots": ["Ola de robots", "Robot wave", "机器人波浪"], "Radar": ["Radar", "Radar", "雷达"], "Presentación del laboratorio": ["Presentación del laboratorio", "Lab presentation", "实验室展示"], "Lo que percibe tu robot": ["Lo que percibe tu robot", "What your robot senses", "机器人感知到的环境"], "Distancia al frente": ["Distancia al frente", "Distance ahead", "前方距离"], "Línea izquierda": ["Línea izquierda", "Left line sensor", "左侧巡线"], "Línea derecha": ["Línea derecha", "Right line sensor", "右侧巡线"], "Luz izquierda": ["Luz izquierda", "Left light", "左侧光线"], "Luz derecha": ["Luz derecha", "Right light", "右侧光线"], "Posición de la cabeza": ["Posición de la cabeza", "Head position", "头部位置"], "Último código IR": ["Último código IR", "Last IR code", "最近的红外码"], "Las lecturas aparecen cuando el robot está conectado.": ["Las lecturas aparecen cuando el robot está conectado.", "Readings appear when the robot is connected.", "机器人连接后即可显示读数。"], "Mando manual": ["Mando manual", "Manual control", "手动控制"], "Tu robot, tus funciones.": ["Tu robot, tus funciones.", "Your robot, your functions.", "你的机器人，由你掌控。"], "Desbloquea el robot para activar sus funciones.": ["Desbloquea el robot para activar sus funciones.", "Unlock the robot to activate its functions.", "解锁机器人后即可启用其功能。"], "Esperando al robot": ["Esperando al robot", "Waiting for robot", "等待机器人"], "Sin eco confirmado": ["Sin eco confirmado", "No confirmed echo", "尚未收到有效回波"], "Lectura actual": ["Lectura actual", "Current reading", "当前读数"], "Negro": ["Negro", "Black", "黑色"], "Blanco": ["Blanco", "White", "白色"], "Fila {row}, columna {col}": ["Fila {row}, columna {col}", "Row {row}, column {col}", "第 {row} 行，第 {col} 列"], "El modo solicitado no es válido.": ["El modo solicitado no es válido.", "The requested mode is invalid.", "请求的模式无效。"], "El efecto solicitado no es válido.": ["El efecto solicitado no es válido.", "The requested effect is invalid.", "请求的效果无效。"], "AUTO": ["AUTOMÁTICO", "AUTOMATIC", "自动模式"]});
Object.assign(messages,{"Elige tu robot": ["Elige tu robot", "Choose your robot", "选择你的机器人"], "Conducir": ["Conducir", "Drive", "驾驶"], "Conducir {robot}": ["Conducir {robot}", "Drive {robot}", "驾驶 {robot}"], "Conectando…": ["Conectando…", "Connecting…", "正在连接…"], "Ocupado": ["Ocupado", "Busy", "使用中"], "No disponible": ["No disponible", "Unavailable", "不可用"], "Dejar de conducir": ["Dejar de conducir", "Finish driving", "结束驾驶"], "Elige otro robot libre.": ["Elige otro robot libre.", "Choose another available robot.", "请选择另一台空闲机器人。"], "Tu control está activo": ["Tu control está activo", "Your controller is active", "你的遥控器已启用"], "Este dispositivo está bloqueado. Puedes seguir viendo la flota.": ["Este dispositivo está bloqueado. Puedes seguir viendo la flota.", "This device is blocked. You can still view the fleet.", "此设备已被禁用，你仍可查看机器人。"], "La sesión ya está abierta en otra pestaña.": ["La sesión ya está abierta en otra pestaña.", "This session is already open in another tab.", "此会话已在另一个标签页打开。"], "Control finalizado.": ["Control finalizado.", "Driving finished.", "驾驶已结束。"], "Acceso de dispositivos": ["Acceso de dispositivos", "Device access", "设备访问权限"], "Bloquear un dispositivo libera y detiene su robot.": ["Bloquear un dispositivo libera y detiene su robot.", "Blocking a device releases and stops its robot.", "禁用设备会释放并停止其机器人。"], "Supervisa las sesiones y gestiona el acceso de cada dispositivo.": ["Supervisa las sesiones y gestiona el acceso de cada dispositivo.", "Monitor sessions and manage access for each device.", "查看会话并管理每个设备的访问权限。"], "Descargar QR de acceso": ["Descargar QR de acceso", "Download access QR", "下载访问二维码"], "Dispositivo habilitado.": ["Dispositivo habilitado.", "Device enabled.", "设备已启用。"], "Dispositivo bloqueado. Robot liberado.": ["Dispositivo bloqueado. Robot liberado.", "Device blocked. Robot released.", "设备已禁用，机器人已释放。"], "Saludo": ["Saludo", "Greeting", "打招呼"], "Giro": ["Giro", "Spin", "旋转"], "Baile": ["Baile", "Dance", "跳舞"]});
Object.assign(messages,{"Pulsa para activar. Vuelve a pulsar para detener.": ["Pulsa para activar. Vuelve a pulsar para detener.", "Tap to start. Tap again to stop.", "点击启动，再次点击停止。"], "Escenas del robot": ["Escenas del robot", "Robot scenes", "机器人表演"], "Rueda de color": ["Rueda de color", "Color wheel", "色轮"], "El color se aplica al elegirlo.": ["El color se aplica al elegirlo.", "Your color applies as you choose it.", "选择颜色后自动应用。"], "Intensidad de luz": ["Intensidad de luz", "Light intensity", "灯光亮度"], "Colores rápidos": ["Colores rápidos", "Quick colors", "快捷颜色"], "Rojo": ["Rojo", "Red", "红色"], "Ámbar": ["Ámbar", "Amber", "琥珀色"], "Verde": ["Verde", "Green", "绿色"], "Cian": ["Cian", "Cyan", "青色"], "Azul": ["Azul", "Blue", "蓝色"], "Violeta": ["Violeta", "Violet", "紫色"], "Blanco": ["Blanco", "White", "白色"], "Respiración": ["Respiración", "Breathing", "呼吸"], "Cometa": ["Cometa", "Comet", "彗星"], "Patrulla": ["Patrulla", "Patrol", "巡逻"], "Fuego": ["Fuego", "Fire", "火焰"], "Destellos": ["Destellos", "Sparkle", "闪烁"], "Aurora": ["Aurora", "Aurora", "极光"], "Hola": ["Hola", "Hello", "你好"], "Éxito": ["Éxito", "Success", "成功"], "Notificación": ["Notificación", "Notification", "通知"], "Voz robótica": ["Voz robótica", "Robot voice", "机器人语音"], "Arcade": ["Arcade", "Arcade", "街机"], "Alarma": ["Alarma", "Alarm", "警报"], "Subir de nivel": ["Subir de nivel", "Level up", "升级"], "Calma": ["Calma", "Calm", "宁静"], "Cuenta atrás": ["Cuenta atrás", "Countdown", "倒计时"], "Activando…": ["Activando…", "Starting…", "正在启动…"], "Reconectando…": ["Reconectando…", "Reconnecting…", "正在重新连接…"], "Esperando confirmación del robot…": ["Esperando confirmación del robot…", "Waiting for robot confirmation…", "等待机器人确认…"], "El robot no confirmó el modo. Vuelve a intentarlo.": ["El robot no confirmó el modo. Vuelve a intentarlo.", "The robot did not confirm the mode. Try again.", "机器人未确认模式，请重试。"], "Listo": ["Listo", "Ready", "就绪"], "Enviando color…": ["Enviando color…", "Sending color…", "正在发送颜色…"], "No se pudo activar el mando. Vuelve a tocarlo.": ["No se pudo activar el mando. Vuelve a tocarlo.", "The controller could not start. Tap it again.", "无法启动控制器，请再次点击。"]});
Object.assign(messages,{"Primero elige un archivo MIDI":["Primero elige un archivo MIDI","Choose a MIDI file first","请先选择 MIDI 文件"]});
Object.assign(messages,{"Actualiza el firmware del robot para activar todos los efectos.":["Actualiza el firmware del robot para activar todos los efectos.","Update this robot’s firmware to unlock all effects.","更新机器人固件以启用全部效果。"],"Este efecto no está disponible en este robot.":["Este efecto no está disponible en este robot.","This effect is unavailable on this robot.","此机器人不支持该效果。"]});
Object.assign(messages,{"Demo test":["Demo test","Demo test","Demo test"],"AJUSTE POR ROBOT":["AJUSTE POR ROBOT","PER-ROBOT ADJUSTMENT","单机器人调整"],"Prueba los movimientos reales de la Demo en una unidad. Los otros robots pueden estar apagados.":["Prueba los movimientos reales de la Demo en una unidad. Los otros robots pueden estar apagados.","Test the actual Demo movements on one robot. The others may be switched off.","在单台机器人上测试演示的实际动作。其他机器人可以关机。"],"Robot para probar":["Robot para probar","Robot to test","测试机器人"],"Tiempos de este robot":["Tiempos de este robot","This robot’s timings","此机器人的时间设置"],"Izquierda 90° (ms)":["Izquierda 90° (ms)","Left 90° (ms)","左转 90°（毫秒）"],"Derecha 90° (ms)":["Derecha 90° (ms)","Right 90° (ms)","右转 90°（毫秒）"],"Izquierda 45° (ms)":["Izquierda 45° (ms)","Left 45° (ms)","左转 45°（毫秒）"],"Derecha 45° (ms)":["Derecha 45° (ms)","Right 45° (ms)","右转 45°（毫秒）"],"Reversa (ms)":["Reversa (ms)","Reverse (ms)","后退（毫秒）"],"Avance (ms)":["Avance (ms)","Forward (ms)","前进（毫秒）"],"Reversa (cm, opcional)":["Reversa (cm, opcional)","Reverse (cm, optional)","后退（厘米，可选）"],"Avance (cm, opcional)":["Avance (cm, opcional)","Forward (cm, optional)","前进（厘米，可选）"],"Puedes ajustar 1 ms; la ejecución usa ciclos de unos 20 ms y comunicación por red. Sin encoders, ángulos y distancias son aproximados y dependen del suelo y la batería. Los cm son una anotación, no cambian los tiempos.":["Puedes ajustar 1 ms; la ejecución usa ciclos de unos 20 ms y comunicación por red. Sin encoders, ángulos y distancias son aproximados y dependen del suelo y la batería. Los cm son una anotación, no cambian los tiempos.","You can adjust by 1 ms; execution uses roughly 20 ms cycles and network communication. Without encoders, angles and distances are approximate and depend on the floor and battery. Centimeters are a note and do not change timings.","可按 1 毫秒调整；实际执行使用约 20 毫秒的周期并通过网络通信。没有编码器，角度与距离仅为近似值，并受地面与电池影响。厘米值仅作记录，不改变动作时间。"],"Medido y validado en este robot":["Medido y validado en este robot","Measured and validated on this robot","已在此机器人上测量并验证"],"Sin esta confirmación, se guarda como perfil de prueba. Editar un valor vuelve a pedir validación.":["Sin esta confirmación, se guarda como perfil de prueba. Editar un valor vuelve a pedir validación.","Without this confirmation, it is saved as a trial profile. Editing a value requires validation again.","未勾选确认时，保存为试用配置。修改数值后需重新验证。"],"Guardar ajustes para este robot":["Guardar ajustes para este robot","Save settings for this robot","保存此机器人的设置"],"Restablecer desde perfil guardado":["Restablecer desde perfil guardado","Reset to saved profile","恢复已保存配置"],"Exportar perfil guardado":["Exportar perfil guardado","Export saved profile","导出已保存配置"],"Exportar perfiles de flota":["Exportar perfiles de flota","Export fleet profiles","导出机群配置"],"Mover las ruedas en esta prueba":["Mover las ruedas en esta prueba","Move wheels in this test","此次测试启用车轮运动"],"La prueba usa el borrador actual; guardar lo aplica a la Demo de flota. Elegir, cargar o guardar nunca inicia movimiento.":["La prueba usa el borrador actual; guardar lo aplica a la Demo de flota. Elegir, cargar o guardar nunca inicia movimiento.","The test uses the current draft; saving applies it to the fleet Demo. Selecting, loading or saving never starts movement.","测试使用当前草稿；保存后将用于机群演示。选择、加载或保存均不会启动运动。"],"Probar un giro":["Probar un giro","Test a turn","测试转向"],"Probar una fase":["Probar una fase","Test a phase","测试阶段"],"Izquierda 45°":["Izquierda 45°","Left 45°","左转 45°"],"Derecha 45°":["Derecha 45°","Right 45°","右转 45°"],"Izquierda 90°":["Izquierda 90°","Left 90°","左转 90°"],"Derecha 90°":["Derecha 90°","Right 90°","右转 90°"],"Reversa":["Reversa","Reverse","后退"],"Giro hacia la pareja":["Giro hacia la pareja","Turn to partner","转向伙伴"],"Saludo por parejas":["Saludo por parejas","Partner greeting","伙伴问候"],"Volver al frente":["Volver al frente","Face front","转回正面"],"Saludo al público":["Saludo al público","Audience greeting","观众问候"],"Solo del robot":["Solo del robot","Robot solo","机器人独舞"],"Avance":["Avance","Forward","前进"],"Luces y sonidos":["Luces y sonidos","Lights and sounds","灯光和声音"],"Secuencia individual completa":["Secuencia individual completa","Complete single-robot sequence","完整单机器人演示"],"Giro hacia la pareja: comienza mirando al frente. Saludo por parejas y Volver al frente: comienza mirando a la pareja. Para los otros pasos y la secuencia completa, comienza al frente. Recoloca el robot antes de repetir una prueba.":["Giro hacia la pareja: comienza mirando al frente. Saludo por parejas y Volver al frente: comienza mirando a la pareja. Para los otros pasos y la secuencia completa, comienza al frente. Recoloca el robot antes de repetir una prueba.","Turn to partner: start facing front. Partner greeting and Face front: start facing the partner. For other steps and the complete sequence, start facing front. Reposition the robot before repeating a test.","转向伙伴：从面向正前方开始。伙伴问候和转回正面：从面向伙伴开始。其他步骤及完整演示从面向正前方开始。重复测试前请重新摆放机器人。"],"Progreso de prueba":["Progreso de prueba","Test progress","测试进度"],"Detener prueba":["Detener prueba","Stop test","停止测试"],"STOP detiene la prueba sin volver automáticamente a la posición inicial. Recoloca el robot antes de continuar.":["STOP detiene la prueba sin volver automáticamente a la posición inicial. Recoloca el robot antes de continuar.","STOP ends the test without automatically returning to the starting position. Reposition the robot before continuing.","STOP 会停止测试，不会自动回到起始位置。继续前请重新摆放机器人。"],"Identidad pendiente":["Identidad pendiente","Identity pending","等待身份信息"],"Selecciona un robot":["Selecciona un robot","Select a robot","选择机器人"],"Borrador sin guardar":["Borrador sin guardar","Unsaved draft","未保存的草稿"],"Sin perfil guardado":["Sin perfil guardado","No saved profile","暂无已保存配置"],"Prueba de {robot}: {phase}":["Prueba de {robot}: {phase}","Testing {robot}: {phase}","测试 {robot}：{phase}"],"Demo de flota en curso.":["Demo de flota en curso.","Fleet Demo running.","机群演示正在运行。"],"Preparando prueba…":["Preparando prueba…","Preparing test…","正在准备测试…"],"Actualiza el gateway para usar Demo test.":["Actualiza el gateway para usar Demo test.","Update the gateway to use Demo test.","更新网关以使用 Demo test。"],"Conecta el robot seleccionado.":["Conecta el robot seleccionado.","Connect the selected robot.","连接所选机器人。"],"Esperando la identidad de esta placa.":["Esperando la identidad de esta placa.","Waiting for this board’s identity.","等待此开发板的身份信息。"],"Actualiza este robot al firmware de Demo.":["Actualiza este robot al firmware de Demo.","Update this robot to the Demo firmware.","将此机器人更新为演示固件。"],"Libera y detén el robot seleccionado.":["Libera y detén el robot seleccionado.","Release and stop the selected robot.","释放并停止所选机器人。"],"Detén los demás robots que estén en movimiento.":["Detén los demás robots que estén en movimiento.","Stop any other robots that are moving.","停止其他正在运动的机器人。"],"Completa los seis tiempos antes de probar movimiento.":["Completa los seis tiempos antes de probar movimiento.","Complete all six timings before testing movement.","测试运动前请填写全部六个时间值。"],"Prueba preparada con movimiento.":["Prueba preparada con movimiento.","Test ready with movement.","运动测试已就绪。"],"Prueba preparada sin mover las ruedas.":["Prueba preparada sin mover las ruedas.","Test ready without wheel movement.","无车轮运动的测试已就绪。"],"La placa cambió. Revisa sus datos antes de probar.":["La placa cambió. Revisa sus datos antes de probar.","The board changed. Review its details before testing.","开发板已更换。测试前请检查其数据。"],"Perfil guardado para {robot}. La flota usará estos tiempos.":["Perfil guardado para {robot}. La flota usará estos tiempos.","Profile saved for {robot}. The fleet will use these timings.","已保存 {robot} 的配置。机群将使用这些时间值。"],"En Demo test":["En Demo test","In Demo test","Demo test 中"],"En espera":["En espera","Standing by","待命"],"Conecta y detén el robot elegido.":["Conecta y detén el robot elegido.","Connect and stop the chosen robot.","连接并停止选定的机器人。"],"Restar 10 ms: Izquierda 90° (ms)":["Restar 10 ms: Izquierda 90° (ms)","Subtract 10 ms: Left 90° (ms)","减少 10 毫秒：左转 90°（毫秒）"],"Restar 1 ms: Izquierda 90° (ms)":["Restar 1 ms: Izquierda 90° (ms)","Subtract 1 ms: Left 90° (ms)","减少 1 毫秒：左转 90°（毫秒）"],"Sumar 1 ms: Izquierda 90° (ms)":["Sumar 1 ms: Izquierda 90° (ms)","Add 1 ms: Left 90° (ms)","增加 1 毫秒：左转 90°（毫秒）"],"Sumar 10 ms: Izquierda 90° (ms)":["Sumar 10 ms: Izquierda 90° (ms)","Add 10 ms: Left 90° (ms)","增加 10 毫秒：左转 90°（毫秒）"],"Restar 10 ms: Derecha 90° (ms)":["Restar 10 ms: Derecha 90° (ms)","Subtract 10 ms: Right 90° (ms)","减少 10 毫秒：右转 90°（毫秒）"],"Restar 1 ms: Derecha 90° (ms)":["Restar 1 ms: Derecha 90° (ms)","Subtract 1 ms: Right 90° (ms)","减少 1 毫秒：右转 90°（毫秒）"],"Sumar 1 ms: Derecha 90° (ms)":["Sumar 1 ms: Derecha 90° (ms)","Add 1 ms: Right 90° (ms)","增加 1 毫秒：右转 90°（毫秒）"],"Sumar 10 ms: Derecha 90° (ms)":["Sumar 10 ms: Derecha 90° (ms)","Add 10 ms: Right 90° (ms)","增加 10 毫秒：右转 90°（毫秒）"],"Restar 10 ms: Izquierda 45° (ms)":["Restar 10 ms: Izquierda 45° (ms)","Subtract 10 ms: Left 45° (ms)","减少 10 毫秒：左转 45°（毫秒）"],"Restar 1 ms: Izquierda 45° (ms)":["Restar 1 ms: Izquierda 45° (ms)","Subtract 1 ms: Left 45° (ms)","减少 1 毫秒：左转 45°（毫秒）"],"Sumar 1 ms: Izquierda 45° (ms)":["Sumar 1 ms: Izquierda 45° (ms)","Add 1 ms: Left 45° (ms)","增加 1 毫秒：左转 45°（毫秒）"],"Sumar 10 ms: Izquierda 45° (ms)":["Sumar 10 ms: Izquierda 45° (ms)","Add 10 ms: Left 45° (ms)","增加 10 毫秒：左转 45°（毫秒）"],"Restar 10 ms: Derecha 45° (ms)":["Restar 10 ms: Derecha 45° (ms)","Subtract 10 ms: Right 45° (ms)","减少 10 毫秒：右转 45°（毫秒）"],"Restar 1 ms: Derecha 45° (ms)":["Restar 1 ms: Derecha 45° (ms)","Subtract 1 ms: Right 45° (ms)","减少 1 毫秒：右转 45°（毫秒）"],"Sumar 1 ms: Derecha 45° (ms)":["Sumar 1 ms: Derecha 45° (ms)","Add 1 ms: Right 45° (ms)","增加 1 毫秒：右转 45°（毫秒）"],"Sumar 10 ms: Derecha 45° (ms)":["Sumar 10 ms: Derecha 45° (ms)","Add 10 ms: Right 45° (ms)","增加 10 毫秒：右转 45°（毫秒）"],"Restar 10 ms: Reversa (ms)":["Restar 10 ms: Reversa (ms)","Subtract 10 ms: Reverse (ms)","减少 10 毫秒：后退（毫秒）"],"Restar 1 ms: Reversa (ms)":["Restar 1 ms: Reversa (ms)","Subtract 1 ms: Reverse (ms)","减少 1 毫秒：后退（毫秒）"],"Sumar 1 ms: Reversa (ms)":["Sumar 1 ms: Reversa (ms)","Add 1 ms: Reverse (ms)","增加 1 毫秒：后退（毫秒）"],"Sumar 10 ms: Reversa (ms)":["Sumar 10 ms: Reversa (ms)","Add 10 ms: Reverse (ms)","增加 10 毫秒：后退（毫秒）"],"Restar 10 ms: Avance (ms)":["Restar 10 ms: Avance (ms)","Subtract 10 ms: Forward (ms)","减少 10 毫秒：前进（毫秒）"],"Restar 1 ms: Avance (ms)":["Restar 1 ms: Avance (ms)","Subtract 1 ms: Forward (ms)","减少 1 毫秒：前进（毫秒）"],"Sumar 1 ms: Avance (ms)":["Sumar 1 ms: Avance (ms)","Add 1 ms: Forward (ms)","增加 1 毫秒：前进（毫秒）"],"Sumar 10 ms: Avance (ms)":["Sumar 10 ms: Avance (ms)","Add 10 ms: Forward (ms)","增加 10 毫秒：前进（毫秒）"]});
const locales=['es','en','zh-CN'];
const read=key=>{try{return localStorage.getItem(key);}catch{return null;}};
const save=(key,value)=>{try{localStorage.setItem(key,value);}catch{/* Preferences are optional in private/restricted browsing. */}};
const normalize=value=>String(value||'es').toLowerCase().startsWith('zh')?'zh-CN':String(value||'es').toLowerCase().startsWith('en')?'en':'es';
let language=normalize(read('bfcs.language')||(typeof navigator!=='undefined'?navigator.language:'es'));
let theme=read('bfcs.theme');if(!['light','dark'].includes(theme))theme=typeof window.matchMedia==='function'&&window.matchMedia('(prefers-color-scheme: dark)').matches?'dark':'light';
function t(key,params={}){const text=messages[key]?.[locales.indexOf(language)]??key;return text.replace(/\{(\w+)\}/g,(_,name)=>Object.hasOwn(params,name)?String(params[name]):`{${name}}`);}
function applyStatic(){
    document.querySelectorAll('[data-i18n]').forEach(el=>{el.textContent=t(el.getAttribute('data-i18n'));});
    for(const attr of ['aria-label','title','placeholder','alt'])document.querySelectorAll(`[data-i18n-${attr}]`).forEach(el=>el.setAttribute(attr,t(el.getAttribute(`data-i18n-${attr}`))));
}
function applyTheme(){
    document.documentElement.setAttribute('data-theme',theme);
    const meta=document.querySelector('meta[name="theme-color"]');if(meta)meta.setAttribute('content',theme==='dark'?'#111c2c':'#f4f4f6');
}
function setLanguage(value){if(!locales.includes(value))return false;language=value;save('bfcs.language',language);document.documentElement.lang=language;applyStatic();return true;}
function setTheme(value){if(!['light','dark'].includes(value))return false;theme=value;save('bfcs.theme',theme);applyTheme();return true;}
document.documentElement.lang=language;applyTheme();
const translate=(value,params={})=>{const key=Object.hasOwn(messages,value)?value:Object.keys(messages).find(key=>messages[key].includes(value));return key?t(key,params):value;};
window.BFCS_I18N=Object.freeze({t,translate,has:key=>Object.hasOwn(messages,key),locales:Object.freeze(locales),get language(){return language;},get theme(){return theme;},setLanguage,setTheme,applyStatic,keys:Object.freeze(Object.keys(messages))});
document.addEventListener('DOMContentLoaded',applyStatic);
})();
