'use strict';
(()=>{
const messages={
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
