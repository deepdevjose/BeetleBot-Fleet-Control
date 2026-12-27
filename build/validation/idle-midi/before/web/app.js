'use strict';
const $=id=>document.getElementById(id), all=selector=>[...document.querySelectorAll(selector)];
const escapeHTML=value=>String(value??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const I18N=window.BFCS_I18N,t=(key,params)=>I18N.translate(key,params);
const errors={DEVICE_BLOCKED:'Este dispositivo está bloqueado. Puedes seguir viendo la flota.',SESSION_CAPACITY:'El acceso está ocupado. Inténtalo de nuevo.',ROBOT_ALREADY_ASSIGNED:'Este robot ya tiene un operador.',ROBOT_UNAVAILABLE:'Robot sin comunicación confirmada.',NOT_ROBOT_OWNER:'No tienes el control de ese robot.',SESSION_EXPIRED:'Tu sesión ha terminado.',INVALID_CREDENTIALS:'Contraseña de administrador incorrecta.',LOGIN_RATE_LIMIT:'Demasiados intentos. Espera un minuto.',AUTH_BUSY:'El acceso está ocupado. Inténtalo de nuevo.',ADMIN_REQUIRED:'Esta acción requiere al administrador.',ALREADY_OWNS_ROBOT:'Libera tu robot antes de solicitar otro.',EXPIRED_COMMAND:'Orden caducada; comprueba la conexión.',REPLAYED_SEQUENCE:'Se rechazó una orden repetida.',ACCOUNT_UPDATE_FAILED:'No se pudo guardar el acceso.',OPERATOR_BLOCKED:'El administrador ha bloqueado este operador. Puedes seguir viendo la flota.',OPERATOR_IN_USE:'Ese operador ya está conectado. Elige otro disponible.',ORIGIN_REJECTED:'Abre el panel desde http://192.168.4.1.',INVALID_HEADERS:'La solicitud no tiene un formato válido.',INVALID_JSON:'No se pudo leer la solicitud.',INVALID_PASSWORD:'Introduce una contraseña de administrador válida.',INVALID_ACCOUNT_UPDATE:'El cambio de acceso no es válido.',AUTH_REQUIRED:'Entra como operador o administrador para controlar.',INVALID_ROBOT:'Robot no válido.',INVALID_COMMAND:'Orden no válida.',INVALID_MOVE:'Movimiento no válido.',UNSUPPORTED_ROUTINE:'El robot no admite esa rutina.',ROUTING_FAILED:'No se pudo enviar la orden al robot.',TELEMETRY_BUSY:'El gateway está ocupado. Espera un momento.',INVALID_MODE:'El modo solicitado no es válido.',INVALID_EFFECT:'El efecto solicitado no es válido.',ROBOT_LOCKED:'Desbloquea el mando para conducir.',FIRMWARE_UPDATE_REQUIRED:'Este robot necesita el firmware del joystick.'};
let user='',role='OBSERVER',ws=null,sequence=0,offset=0,lastPong=0,lastFleet=0,fleet=null,owned='',held=null,running=null,reconnect=null,noticeTimer=null;
let controlSocketReady=false,connecting=null,claimPending=false,leaving=false,sessionRequest=null,connectionReplaced=false;
let socketGeneration=0,ownershipRevision=null,lastSnapshotMs=null;
const requests=new Map();
let currentView='gallery',controlTab='drive',editorRows=Array(8).fill(0);
let selectedRobot='',gallerySignature='',joystickPointer=null,lastJoystickSend=0,swipeStart=null,swipeIgnoreUntil=0;
let samples=[],capturing=false,captureStart=0,wsRtt=null,publicFetching=false,accountSignature='',loginPending=false;
const pending=new Map(),serverNow=()=>Math.round(performance.now()+offset)>>>0,diff=(a,b)=>(a-b)>>>0;
function notice(text){$('notice').textContent=t(errors[text]||text);$('notice').hidden=false;clearTimeout(noticeTimer);noticeTimer=setTimeout(()=>$('notice').hidden=true,4500);}
let lastLink={online:false,label:'Conectando al gateway'};
function link(online,label){lastLink={online,label};$('link-dot').className='dot'+(online?' green':' red');$('link-label').textContent=t(label);}
async function api(path,body){
    const controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),body?8000:5000);
    try{
        const result=await fetch(path,{method:body?'POST':'GET',credentials:'same-origin',cache:'no-store',signal:controller.signal,headers:body?{'Content-Type':'application/json','X-BFCS':'1'}:{},body:body?JSON.stringify(body):undefined});
        let data;try{data=await result.json();}catch(error){if(error.name==='AbortError')throw error;throw Error(t('Respuesta no válida del gateway.'));}
        if(!result.ok)throw Error(t(errors[data.result]||data.result)||t('No se pudo conectar.'));return data;
    }catch(error){
        if(error.name==='AbortError')throw Error(t('El gateway no respondió a tiempo. Comprueba su conexión e inténtalo de nuevo.'));
        if(error instanceof TypeError)throw Error(t('Se perdió la conexión. Vuelve a la red BeetleBot-Fleet.'));throw error;
    }finally{clearTimeout(timeout);}
}
function send(action,extra={}){
    if(!user||!ws||ws.readyState!==WebSocket.OPEN||!controlSocketReady)return false;
    const n=++sequence;ws.send(JSON.stringify({version:1,sequence:n,at_ms:serverNow(),action,...extra}));
    if(action==='PING'){pending.set(n,performance.now());if(pending.size>20)pending.delete(pending.keys().next().value);}return n;
}
function stopMotion(emit=true){const target=owned;held=null;running=null;all('[data-direction]').forEach(b=>b.classList.remove('held'));resetJoystick();if(emit&&target)send('STOP',{robot_id:target});}
function hasControl(){return controlSocketReady&&!!user&&!!owned&&!!fleet&&performance.now()-lastFleet<1300&&performance.now()-lastPong<350&&fleet.robots.some(r=>r.id===owned&&r.owner===user&&r.controllable&&!r.locked&&(role==='ADMIN'||(r.id===selectedRobot&&currentView==='control')));}
function controlState(){
    $('stop-all').disabled=!controlSocketReady;
    const active=hasControl(),r=fleet?.robots.find(r=>r.id===(role==='ADMIN'&&owned?owned:selectedRobot)),mine=!!user&&r?.owner===user;
    all('[data-direction],[data-routine],#speed,#stop').forEach(b=>b.disabled=!active);
    $('release').disabled=!owned;
    $('control-robot').textContent=(role==='ADMIN'?owned:selectedRobot)||t('Selecciona un robot');
    $('control-status').textContent=active?t('DESBLOQUEADO'):mine?t('BLOQUEADO'):r?.owner?t('EN USO'):t('VISTA PREVIA');
    $('control-help').textContent=t(mine?(r.locked?'Desbloquea el mando para conducir.':'Arrastra para mover. Suelta para parar.'):'Elige un robot libre para comenzar.');
    $('joystick').setAttribute('aria-disabled',String(!active||!r?.differential));
    $('remote-stop').disabled=!controlSocketReady||!mine;
    $('remote-lock').disabled=!controlSocketReady||!mine||!!r?.locked;
    $('remote-activate').disabled=!!user&&(!controlSocketReady||!r?.controllable||!!(r.owner&&!mine)||!!(owned&&owned!==selectedRobot)||!!(mine&&!r.locked));
    $('activate-label').textContent=t(mine?'Desbloquear mando':'Desbloquear robot');
    $('access-menu').hidden=role==='ADMIN';
    renderRobotFunctions(r,active);
    if(!active&&(held||running))stopMotion();
}
function updateIdentity(){
    document.body.setAttribute('data-role',role);
    $('username').textContent=role==='ADMIN'?'admin':'';
    $('role').textContent=role==='ADMIN'?t('Administrador'):'';
    $('logout').hidden=role!=='ADMIN';$('admin-panel').hidden=role!=='ADMIN';$('stop-all').hidden=role!=='ADMIN';
    $('open-admin').hidden=role==='ADMIN';$('access-menu').hidden=role==='ADMIN';
    $('summary-access').textContent=role==='ADMIN'?t('Admin'):t('Público');
    $('summary-access-copy').textContent=t('Controles según tu rol');
}
async function refreshPublic(){
    if(controlSocketReady||publicFetching||document.hidden)return;publicFetching=true;
    const generation=socketGeneration;
    try{
        const d=await api('/api/fleet');
        if(generation===socketGeneration&&!controlSocketReady&&acceptSnapshot(d)){fleet=d;lastFleet=performance.now();offset=d.server_ms-performance.now();renderFleet(d);link(true,'Supervisión en vivo');}
        $('startup-loader').hidden=true;
    }catch{
        if(!controlSocketReady){link(false,'Sin conexión al gateway');$('startup-label').textContent=t('Conéctate a BeetleBot-Fleet para comenzar.');$('startup-retry').hidden=false;controlState();}
    }finally{publicFetching=false;}
}
function openLogin(){
    $('login').hidden=false;$('login-error').textContent='';$('password').value='';
    $('user').value='admin';renderLoginCopy();$('login-submit').disabled=false;$('password').focus();
}
function renderLoginCopy(){
    $('login-mode-label').textContent=t('ADMINISTRACIÓN');$('login-title').textContent=t('Gestiona tu laboratorio.');
    $('login-copy').textContent=t('Solo el administrador necesita contraseña.');$('login-submit').textContent=t('Entrar como administrador →');
}
function closeLogin(){$('login').hidden=true;$('password').value='';}
async function ensureSession(){
    if(sessionRequest)return sessionRequest;
    sessionRequest=(async()=>{
        const me=await api('/api/session',{});
        user=me.user;role=me.role;offset=me.server_ms-performance.now();updateIdentity();return me;
    })();
    try{return await sessionRequest;}finally{sessionRequest=null;}
}
function acceptSnapshot(data){
    if(Number.isInteger(data.ownership_revision)){
        if(ownershipRevision!==null&&(data.ownership_revision-ownershipRevision|0)<0)return false;
        if(data.ownership_revision!==ownershipRevision)lastSnapshotMs=null;
        ownershipRevision=data.ownership_revision;
    }
    if(lastSnapshotMs!==null&&(data.server_ms-lastSnapshotMs|0)<0)return false;
    lastSnapshotMs=data.server_ms;return true;
}
function applyOwnershipResult(data){
    if(!data.robot_id||!acceptSnapshot(data))return;
    const robot=fleet?.robots.find(item=>item.id===data.robot_id);
    if(!robot)return;
    for(const key of ['owner','locked','stop_pending','controllable'])if(key in data)robot[key]=data[key];
    renderFleet(fleet);
}
function request(action,extra={}){
    return new Promise((resolve,reject)=>{
        const number=send(action,extra);
        if(!number){reject(Error(t('Se perdió la conexión. Vuelve a la red BeetleBot-Fleet.')));return;}
        const timer=setTimeout(()=>{requests.delete(number);reject(Error(t('El gateway no respondió a tiempo. Comprueba su conexión e inténtalo de nuevo.')));},4000);
        requests.set(number,{resolve,reject,timer});
    });
}
function settleRequests(error){
    for(const item of requests.values()){clearTimeout(item.timer);item.reject(error);}requests.clear();
}
async function connect(){
    if(controlSocketReady&&ws?.readyState===WebSocket.OPEN)return;
    if(connecting)return connecting;
    connecting=openSocket();
    try{await connecting;}finally{connecting=null;}
}
async function openSocket(){
    const generation=++socketGeneration;
    if(document.hidden)throw Error(t('Se perdió la conexión. Vuelve a la red BeetleBot-Fleet.'));
    await ensureSession();
    const me=await api('/api/me');
    if(generation!==socketGeneration||document.hidden)throw Error(t('Control finalizado.'));
    if(!me.ws_ticket)throw Error(t('La sesión ya está abierta en otra pestaña.'));
    offset=me.server_ms-performance.now();
    const socket=new WebSocket(`${location.protocol==='https:'?'wss:':'ws:'}//${location.host}/ws`);
    ws=socket;sequence=0;pending.clear();controlSocketReady=false;ownershipRevision=null;lastSnapshotMs=null;link(false,'Activando controles…');
    return new Promise((resolve,reject)=>{
        const timeout=setTimeout(()=>{reject(Error(t('El gateway no respondió a tiempo. Comprueba su conexión e inténtalo de nuevo.')));socket.close();},5000);
        socket.onopen=()=>{if(socket===ws)socket.send(JSON.stringify({version:1,action:'AUTH',ticket:me.ws_ticket}));};
        socket.onmessage=event=>{
            if(socket!==ws)return;let d;try{d=JSON.parse(event.data);}catch{return;}
            if(d.type==='AUTH_OK'){
                clearTimeout(timeout);$('notice').hidden=true;controlSocketReady=true;offset=d.server_ms-performance.now();lastPong=performance.now();send('PING');resolve();controlState();
            }else if(d.type==='PONG'){
                const now=performance.now(),started=pending.get(d.request);
                if(started!==undefined){wsRtt=now-started;offset=d.server_ms+wsRtt/2-now;pending.delete(d.request);}lastPong=now;link(true,'Control conectado');
            }else if(d.type==='FLEET'){
                if(!acceptSnapshot(d))return;
                $('startup-loader').hidden=true;lastFleet=performance.now();fleet=d;renderFleet(d);recordSample(d);
            }else if(d.type==='RESULT'){
                applyOwnershipResult(d);
                const item=requests.get(d.request);
                if(item){
                    clearTimeout(item.timer);requests.delete(d.request);
                    if(['OK','ROUTED','STOP_REQUESTED'].includes(d.result))item.resolve(d);
                    else {const error=Error(t(errors[d.result]||d.result));error.code=d.result;item.reject(error);}
                }
                else if(!['OK','ROUTED','STOP_REQUESTED'].includes(d.result)){notice(d.result);if(['ROUTING_FAILED','INVALID_MODE','INVALID_EFFECT','UNSUPPORTED_ROUTINE','FIRMWARE_UPDATE_REQUIRED'].includes(d.result))stopMotion();}
            }
        };
        socket.onclose=event=>{
            clearTimeout(timeout);const error=Error(t('Se perdió la conexión. Vuelve a la red BeetleBot-Fleet.'));reject(error);
            if(socket!==ws)return;ws=null;controlSocketReady=false;settleRequests(error);stopMotion(false);owned='';
            if(event?.code===4001){connectionReplaced=true;notice(t('El control se abrió en otra pestaña.'));}
            if(role!=='ADMIN'){currentView='gallery';document.body.setAttribute('data-view','gallery');if(location.hash)location.hash='';}
            controlState();refreshPublic();
            scheduleReconnect();
        };
        socket.onerror=()=>socket.close();
    });
}
function scheduleReconnect(){
    clearTimeout(reconnect);
    if(document.hidden||!user||connectionReplaced)return;
    reconnect=setTimeout(()=>connect().catch(()=>scheduleReconnect()),750);
}
function closeControlSocket(){
    clearTimeout(reconnect);
    ++socketGeneration;
    const socket=ws;ws=null;controlSocketReady=false;stopMotion(false);owned='';
    settleRequests(Error(t('Control finalizado.')));if(socket)socket.close();
}
async function leaveControl(){
    if(leaving)return;
    leaving=true;const robot=owned;stopMotion(false);
    try{
        if(robot)await request('RELEASE',{robot_id:robot});
    }catch(error){closeControlSocket();notice(error.message);scheduleReconnect();}
    finally{
        currentView='gallery';document.body.setAttribute('data-view','gallery');location.hash='';
        leaving=false;controlState();await refreshPublic();
    }
}
async function driveSelectedRobot(){
    const robot=fleet?.robots.find(r=>r.id===selectedRobot);
    if(claimPending||leaving||!robot?.controllable||(robot.owner&&robot.owner!==user))return;
    claimPending=true;controlState();
    connectionReplaced=false;
    try{
        await connect();await claimRobot(robot.id);
        if(!controlSocketReady)throw Error(t('Se perdió la conexión. Vuelve a la red BeetleBot-Fleet.'));
        // RESULT carries the gateway's committed ownership revision.
        owned=robot.id;selectedRobot=robot.id;
        const confirmed=fleet?.robots.find(item=>item.id===robot.id);
        if(confirmed){confirmed.owner=user;confirmed.locked=false;}
        setControlTab('drive');location.hash='control/'+robot.id;syncRoute();window.scrollTo?.({top:0,behavior:'instant'});
    }catch(error){notice(error.message);if(!controlSocketReady)scheduleReconnect();await refreshPublic();}
    finally{claimPending=false;controlState();}
}
async function claimRobot(id){
    try{return await request('CLAIM',{robot_id:id});}
    catch(error){
        // A replaced connection requests STOP before accepting a new owner.
        // Wait for that acknowledgement within this same button press.
        const deadline=performance.now()+2000;
        while(error.code==='ROBOT_UNAVAILABLE'&&controlSocketReady&&performance.now()<deadline){
            const robot=fleet?.robots.find(item=>item.id===id);
            if(!robot?.online||(robot.owner&&robot.owner!==user))break;
            if(robot.controllable)return request('CLAIM',{robot_id:id});
            if(!robot.stop_pending)break;
            await new Promise(resolve=>setTimeout(resolve,100));
        }
        throw error;
    }
}
async function showDashboard(me){
    user=me.user;role=me.role;closeLogin();updateIdentity();if(fleet)renderFleet(fleet);await connect();
}
function renderFleet(d){
    const previous=owned;owned=user?(d.robots.find(r=>r.owner===user)?.id||''):'';
    if(previous&&previous!==owned){stopMotion(false);if(role!=='ADMIN'&&currentView==='control'){currentView='gallery';document.body.setAttribute('data-view','gallery');location.hash='';}}
    const count=d.robots.filter(r=>r.online).length;
    $('online-count').textContent=t('{n} / 4 online',{n:count});$('summary-online').innerHTML=`${count}<span> / 4</span>`;$('summary-owned').textContent=d.robots.filter(r=>r.owner).length;
    $('last-update').textContent=t('Actualizado {time} · Red local',{time:new Date().toLocaleTimeString(I18N.language)});
    if(!selectedRobot||!d.robots.some(r=>r.id===selectedRobot))selectedRobot=owned||d.robots[0]?.id||'';
    if(role==='ADMIN'){gallerySignature='';renderAdminRobots(d);}else renderGallery(d);
    if(running&&performance.now()-running.started>750){const robot=d.robots.find(r=>r.id===owned);if(running.mode?robot?.mode!==running.mode:!robot?.routine)running=null;}
    controlState();
    if(role==='ADMIN'&&!previous&&owned&&innerWidth<=750)document.querySelector('.control-panel').scrollIntoView({block:'start'});
    if(role==='ADMIN')renderAdmin(d);
}
const modeLabels={MANUAL:'Mando manual',LINE:'Seguir línea',AVOID:'Evitar obstáculos',FOLLOW:'Seguir un objeto',LIGHT:'Seguir la luz'};
const effectCodes=['COLOR','RAINBOW','CHASE','BLINK','OFF','BEEP','MELODY','SYMBOL','MATRIX','SERVO','BRIGHTNESS'];
function syncRoute(){
    const match=(location.hash||'').match(/^#control\/(BB-00[1-4])$/);
    const allowed=match&&owned===match[1]&&controlSocketReady;
    if(currentView==='control'&&!allowed&&role!=='ADMIN'){leaveControl();return;}
    if(match&&!allowed){history.replaceState(null,'',location.pathname+location.search);}
    if(allowed)selectedRobot=match[1];currentView=allowed?'control':'gallery';document.body.setAttribute('data-view',currentView);
    if(fleet)renderFleet(fleet);else controlState();
}
function setControlTab(tab){
    if(!['drive','modes','effects','sensors'].includes(tab))return;
    if(held)stopMotion();controlTab=tab;document.body.setAttribute('data-control-tab',tab);
    all('[data-control-tab]').forEach(b=>{if(b.tagName==='BUTTON')b.setAttribute('aria-pressed',String(b.dataset.controlTab===tab));});
}
function renderRobotFunctions(r,active){
    $('screen-robot').textContent=selectedRobot||'—';const state=r?robotState(r):{key:'Sin conexión',kind:'offline'};
    $('screen-status').textContent=t(state.key);$('screen-status').className=`availability ${state.kind}`;
    $('navigate-control').setAttribute('aria-label',t('Conducir {robot}',{robot:selectedRobot||'—'}));
    $('navigate-control').disabled=claimPending||leaving||!r?.controllable||!!(r?.owner&&r.owner!==user)||performance.now()-lastFleet>1300;
    $('navigate-control').textContent=t(claimPending?'Conectando…':r?.owner&&r.owner!==user?'Ocupado':r?.online&&r?.stop_pending?'Liberando…':!r?.controllable?'No disponible':'Conducir');
    $('screen-stop').disabled=!controlSocketReady||!user||r?.owner!==user;
    $('function-access').textContent=active?t('Tu robot, tus funciones.'):t('Desbloquea el robot para activar sus funciones.');
    $('feature-unlock').hidden=active;$('feature-unlock').disabled=$('remote-activate').disabled;
    $('feature-unlock').textContent=t(r?.owner===user&&user?'Desbloquear mando':'Desbloquear robot');
    $('feature-update').hidden=!r?.online||!!(r.modes&&r.effects);
    $('mode-state').textContent=t(modeLabels[r?.mode||'MANUAL']||'Mando manual');
    const names=['LINE','AVOID','FOLLOW','LIGHT'];
    all('[data-mode]').forEach(b=>{b.disabled=!active||!((r?.modes||0)&(1<<names.indexOf(b.dataset.mode)));b.setAttribute('aria-pressed',String(r?.mode===b.dataset.mode));});
    all('[data-effect]').forEach(b=>b.disabled=!active||!((r?.effects||0)&(1<<effectCodes.indexOf(b.dataset.effect))));
    all('[data-routine]').forEach(b=>b.disabled=!active||!((r?.routines||0)&(1<<(Number(b.dataset.routine)-1))));
    $('auto-speed').disabled=$('light-threshold').disabled=!active||!r?.modes;
    $('rgb-color').disabled=$('buzzer-note').disabled=!active||!r?.effects;
    $('head-angle').disabled=!active||!((r?.effects||0)&(1<<9));$('matrix-brightness').disabled=!active||!((r?.effects||0)&(1<<10));
    const servoLimit=Number.isInteger(r?.servo_limit)?Math.max(0,Math.min(30,r.servo_limit)):30;
    $('head-angle').min=-servoLimit;$('head-angle').max=servoLimit;
    $('head-angle-value').textContent=`${90+Number($('head-angle').value)}°`;
    $('matrix-clear').disabled=!active||!((r?.effects||0)&(1<<8));
    all('[data-pixel]').forEach((button,i)=>{button.disabled=!active||!((r?.effects||0)&(1<<8));button.setAttribute('aria-label',t('Fila {row}, columna {col}',{row:Math.floor(i/8)+1,col:i%8+1}));});
    const data=r?.sensors||{},ready=!!r?.online&&!!data.ready;
    $('sensor-distance').textContent=ready&&Number.isFinite(data.distance_cm)?`${data.distance_cm} cm`:'—';
    $('sensor-ready').textContent=t(!ready?'Esperando al robot':data.servo_settled===false?'Esperando posición estable':data.distance_cm===null?'Sin eco confirmado':'Lectura actual');
    $('sensor-line-left').textContent=ready?t(data.line_left?'Negro':'Blanco'):'—';$('sensor-line-right').textContent=ready?t(data.line_right?'Negro':'Blanco'):'—';
    for(const side of ['left','right']){const value=data['light_'+side]||0;$('sensor-light-'+side).value=ready?value:0;$('sensor-light-'+side+'-value').textContent=ready?String(value):'—';}
    $('sensor-head').textContent=ready&&data.servo_settled!==false?`${90+Number(data.servo_deg||0)}°`:'—';
    $('sensor-ir').textContent=r?.ir_code?'0x'+(Number(r.ir_code)>>>0).toString(16).toUpperCase().padStart(8,'0'):'—';
}
function startAuto(mode){
    if(!hasControl())return;stopMotion(false);running={mode,started:performance.now()};
    send('MODE',{robot_id:owned,mode,speed:Number($('auto-speed').value)||100,threshold:Number($('light-threshold').value)||3000});
}
function sendEffect(effect,value){
    if(!hasControl())return;
    const body={robot_id:owned,effect,value:0,duration_ms:200};
    if(['COLOR','CHASE','BLINK'].includes(effect))body.value=parseInt($('rgb-color').value.slice(1),16)||0;
    if(effect==='BEEP')body.value=Number($('buzzer-note').value)||262;
    if(value!==undefined)body.value=Number(value);
    if(effect==='MATRIX')body.pixels=editorRows.map(n=>n.toString(16).padStart(2,'0')).join('');
    send('EFFECT',body);
}
function renderEditor(){all('[data-pixel]').forEach((button,i)=>button.setAttribute('aria-pressed',String(!!(editorRows[Math.floor(i/8)]&(1<<(7-i%8))))));}
function renderAdminRobots(d){
    $('fleet').innerHTML=d.robots.map((r,i)=>{
        const mine=!!user&&r.owner===user;
        const button=!user?`<button class="quiet" data-login="operator">${t('Entrar para controlar ↗')}</button>`:mine?`<button data-release="${escapeHTML(r.id)}" class="quiet" ${!controlSocketReady?'disabled':''}>${t('Liberar control')}</button>`:r.owner?`<button data-release="${escapeHTML(r.id)}" ${role==='ADMIN'&&controlSocketReady?'':'disabled'}>${role==='ADMIN'?t('Revocar control'):t('Asignado')}</button>`:`<button class="${r.controllable?'primary':'quiet'}" data-claim="${escapeHTML(r.id)}" ${!r.controllable||owned||!controlSocketReady?'disabled':''}>${t('Solicitar control ↗')}</button>`;
        return `<article class="robot-card ${mine?'mine':''} ${!r.online?'offline':''}"><div class="robot-top"><div><span class="robot-kicker">${t('UNIDAD {n}',{n:'0'+(i+1)})}</span><h2 class="robot-id">${escapeHTML(r.id)}</h2></div><span class="robot-status"><i class="dot ${r.controllable?'green':''}"></i>${r.controllable?t('Disponible en red'):r.online?t('Confirmando'):t('Desconectado')}</span></div><div class="robot-art" aria-hidden="true"><img src="/assets/beetlebot.webp" alt="" width="120" height="114"><span class="art-label">${escapeHTML(r.profile||'BEETLEBOT')}</span></div><div class="robot-meta"><div><small>${t('Operador')}</small><strong>${escapeHTML(r.owner||t('Sin asignar'))}</strong></div><div><small>${t('Estado / rutina')}</small><strong>${escapeHTML(r.online?t(r.movement):t('Sin confirmar'))}${r.routine?` · 0${Number(r.routine)}`:''}</strong></div><div><small>${t('Último contacto')}</small><strong>${r.online?`${Number(r.age_ms)} ms`:'—'}</strong></div><div><small>${t('ACK de comando')}</small><strong>${r.ack_sequence?`${Number(r.ack_rtt_ms)} ms`:'—'}</strong></div></div><div class="robot-footer"><span>${mine?t('ASIGNADO A TI'):r.owner?t('EN OPERACIÓN'):t('CONTROL EXCLUSIVO')}</span>${button}</div></article>`;
    }).join('');
}
function robotState(r){
    if(!r.online)return{key:'Sin conexión',kind:'offline'};
    if(r.owner){
        if(r.owner===user)return r.locked?{key:'Bloqueado',kind:'locked'}:r.movement!=='STOP'?{key:'En uso',kind:'mine'}:{key:'Desbloqueado',kind:'mine'};
        return{key:'Ocupado',kind:'busy'};
    }
    return r.controllable?{key:'Libre',kind:'free'}:{key:'Bloqueado',kind:'locked'};
}
function renderGallery(d){
    const signature=d.robots.map(r=>r.id).join('|');
    if(gallerySignature!==signature){
        gallerySignature=signature;
        $('fleet').innerHTML=d.robots.map((r,i)=>`<button class="fleet-card" data-select="${escapeHTML(r.id)}" type="button"><span class="card-header"><strong>${escapeHTML(r.id)}</strong><span class="availability"><i class="dot"></i><span class="card-state"></span></span></span><span class="robot-art" aria-hidden="true"><img src="/assets/beetlebot.webp" alt="" width="640" height="606" draggable="false"></span><span class="card-caption"><small></small></span></button>`).join('');
        $('gallery-dots').innerHTML=d.robots.map((r,i)=>`<button class="gallery-dot" data-select="${escapeHTML(r.id)}" aria-label="${escapeHTML(t('Elegir {robot}',{robot:r.id}))}" type="button"></button>`).join('');
    }
    const selected=Math.max(0,d.robots.findIndex(r=>r.id===selectedRobot));
    if(d.robots[selected]){const message=`${d.robots[selected].id} · ${t(robotState(d.robots[selected]).key)}`;if($('selection-announcement').textContent!==message)$('selection-announcement').textContent=message;}
    all('.fleet-card').forEach((card,i)=>{
        const r=d.robots[i],state=robotState(r),delta=(i-selected+6)%4-2,distance=Math.abs(delta);
        card.classList.toggle('selected',i===selected);card.setAttribute('aria-pressed',String(i===selected));card.setAttribute('aria-label',`${r.id} · ${t(state.key)}`);card.tabIndex=i===selected?0:-1;
        card.style.setProperty('--shift',`${delta*(innerWidth<=650?40:53)}px`);card.style.setProperty('--drop',`${distance*19}px`);card.style.setProperty('--tilt',`${delta*7}deg`);card.style.setProperty('--scale',String(1-distance*.09));card.style.setProperty('--layer',String(4-distance));card.style.setProperty('--fade',distance?'0.72':'1');
        card.querySelector('.availability').className=`availability ${state.kind}`;card.querySelector('.card-state').textContent=t(state.key);
        card.querySelector('.card-caption small').textContent=t(!r.online?'Enciende el robot para conectar.':r.owner===user&&user?'Tu control está activo':r.owner?'Elige otro robot libre.':'Desliza para elegir');
    });
    all('.gallery-dot').forEach((dot,i)=>{dot.setAttribute('aria-current',String(i===selected));dot.setAttribute('aria-label',t('Elegir {robot}',{robot:d.robots[i].id}));});
}
function selectRobot(id){if(!id||id===selectedRobot)return;stopMotion();selectedRobot=id;if(fleet){renderGallery(fleet);controlState();}}
function stepRobot(step){if(!fleet)return;const index=Math.max(0,fleet.robots.findIndex(r=>r.id===selectedRobot));selectRobot(fleet.robots[(index+step+fleet.robots.length)%fleet.robots.length].id);}
function resetJoystick(){
    joystickPointer=null;
    $('joystick').classList.remove('dragging');$('joystick').style?.setProperty('--joy-x','0px');$('joystick').style?.setProperty('--joy-y','0px');
    $('joystick-speed').textContent='0%';$('joystick-power').style?.setProperty('width','0%');
}
function joystickMix(x,y){
    const radius=Math.hypot(x,y),distance=Math.min(1,radius),power=Math.max(0,(distance-.12)/.88);
    if(!power)return{left:0,right:0,percent:0,x:0,y:0};
    x/=radius;y/=radius;const l=-y+x,r=-y-x,scale=Math.max(1,Math.abs(l),Math.abs(r)),effort=160*power;
    return{left:Math.round(l/scale*effort),right:Math.round(r/scale*effort),percent:Math.round(power*100),x:x*distance,y:y*distance};
}
function moveJoystick(event){
    if(event.pointerId!==joystickPointer||!hasControl())return;
    const rect=$('joystick').getBoundingClientRect(),radius=rect.width*.34,mix=joystickMix((event.clientX-rect.left-rect.width/2)/radius,(event.clientY-rect.top-rect.height/2)/radius);
    running=null;held={command:'DRIVE',left:mix.left,right:mix.right};
    $('joystick').style.setProperty('--joy-x',`${mix.x*radius}px`);$('joystick').style.setProperty('--joy-y',`${mix.y*radius}px`);$('joystick-speed').textContent=`${mix.percent}%`;$('joystick-power').style.width=`${mix.percent}%`;
    if(performance.now()-lastJoystickSend>=50){send('DRIVE',{robot_id:owned,left:mix.left,right:mix.right});lastJoystickSend=performance.now();}
}
function renderAdmin(d){
    const h=d.health||{},format=n=>Number(n||0).toLocaleString(I18N.language);
    $('health').innerHTML=[[t('Estaciones'),`${h.stations??'—'} / 10`],[t('Heap libre'),`${Math.round((h.heap||0)/1024)} KB`],[t('RTT WebSocket'),wsRtt===null?'—':`${Math.round(wsRtt)} ms`],[t('Stack router'),`${format(h.router_stack_bytes)} B`],[t('Loop máximo'),`${format(h.max_loop_us)} µs`],[t('ACK sin confirmar'),format(h.ack_timeouts)]].map(([a,b])=>`<div><span>${a}</span><strong>${b}</strong></div>`).join('');
    const sessions=d.sessions||[];$('session-count').textContent=t('{n} conectadas',{n:sessions.filter(s=>s.connected).length});
    $('sessions').innerHTML=sessions.map(s=>`<tr><td>${escapeHTML(s.user)}</td><td>${s.connected?t('Conectado'):t('Desconectado')}<small>${t('Heartbeat {ms} ms · {min} min de sesión',{ms:diff(d.server_ms,s.heartbeat_ms),min:Math.ceil(s.expires_in_ms/60000)})}</small></td><td>${escapeHTML(d.robots.find(r=>r.owner===s.user)?.id||'—')}</td></tr>`).join('');
    const selected=$('assign-session').value,options=sessions.filter(s=>s.connected).map(s=>`<option value="${Number(s.id)}">${escapeHTML(s.user)}</option>`).join('');
    if($('assign-session').innerHTML!==options){$('assign-session').innerHTML=options;if([...$('assign-session').options].some(o=>o.value===selected))$('assign-session').value=selected;}
    $('events').innerHTML=[...(d.events||[])].reverse().map(e=>`<li><time>+${Math.floor(e.at_ms/1000)}s</time>${escapeHTML(t(e.text))}</li>`).join('');
    const accounts=d.accounts||[],signature=JSON.stringify(accounts);
    if(signature!==accountSignature){accountSignature=signature;$('operator-access').innerHTML=accounts.map((a,i)=>`<label class="operator-row"><span class="operator-avatar">0${i+1}</span><span class="operator-name">${escapeHTML(a.user)}<small>${a.enabled?t('Habilitado para conducir'):t('Bloqueado · solo supervisión')}</small></span><span class="switch"><input type="checkbox" data-operator="${escapeHTML(a.user)}" data-session="${Number(a.session_id)}" aria-label="${escapeHTML(t('Habilitar {user}',{user:a.user}))}" ${a.enabled?'checked':''}><span aria-hidden="true"></span></span></label>`).join('');}
}
function recordSample(d){
    if(!capturing||samples.length>=3601)return;
    samples.push({source:d.synthetic?'synthetic':'gateway',elapsed_ms:Math.round(performance.now()-captureStart),gateway_ms:d.server_ms,ws_rtt_ms:wsRtt,health:d.health,robots:d.robots.map(r=>({id:r.id,online:r.online,age_ms:r.age_ms,ack_rtt_ms:r.ack_rtt_ms,ack_sequence:r.ack_sequence,rx:r.rx,sequence_gaps:r.sequence_gaps,heap:r.heap,min_heap:r.min_heap,stack_free_bytes:r.stack_free_bytes,watchdog_stops:r.watchdog_stops}))});
    $('capture-status').textContent=t('{n} muestras · {min} min',{n:samples.length,min:Math.floor((performance.now()-captureStart)/60000)});
    if(samples.length===3601){capturing=false;$('capture').textContent=t('Registro completo');}
}
function renderPreferences(){
    $('language').value=I18N.language;
    const label=t(I18N.theme==='dark'?'Cambiar a tema claro':'Cambiar a tema oscuro');
    $('theme-toggle').setAttribute('aria-label',label);$('theme-toggle').setAttribute('title',label);
    $('theme-toggle').setAttribute('aria-pressed',String(I18N.theme==='dark'));
}
function refreshLanguage(){
    const messages=['login-error','account-feedback','notice'];
    for(const id of messages)if($(id).textContent)$(id).textContent=t($(id).textContent);
    I18N.applyStatic();renderPreferences();updateIdentity();controlState();renderLoginCopy();accountSignature='';
    gallerySignature='';if(fleet)renderFleet(fleet);link(lastLink.online,lastLink.label);
    $('capture').textContent=t(capturing?'Detener registro':'Registrar mediciones');
    if(samples.length)$('capture-status').textContent=t('{n} muestras · {min} min',{n:samples.length,min:Math.floor((performance.now()-captureStart)/60000)});
}
$('navigate-control').onclick=driveSelectedRobot;
$('back-to-robots').onclick=()=>leaveControl();
window.addEventListener('hashchange',syncRoute);
all('button[data-control-tab]').forEach(button=>button.onclick=()=>setControlTab(button.dataset.controlTab));
$('screen-stop').onclick=()=>stopMotion();$('feature-unlock').onclick=()=>$('remote-activate').onclick();
all('[data-mode]').forEach(button=>button.onclick=()=>startAuto(button.dataset.mode));
all('[data-effect]').forEach(button=>button.onclick=()=>sendEffect(button.dataset.effect,button.dataset.value));
$('auto-speed').oninput=()=>{$('auto-speed-value').textContent=`${$('auto-speed').value} / 160`;};
$('light-threshold').oninput=()=>{$('light-threshold-value').textContent=$('light-threshold').value;};
$('auto-speed').onchange=$('light-threshold').onchange=()=>{if(running?.mode)startAuto(running.mode);};
$('head-angle').oninput=()=>{$('head-angle-value').textContent=`${90+Number($('head-angle').value)}°`;};
$('head-angle').onchange=()=>sendEffect('SERVO',Number($('head-angle').value));
$('matrix-brightness').oninput=()=>{$('matrix-brightness-value').textContent=`${$('matrix-brightness').value} / 15`;};
$('matrix-brightness').onchange=()=>sendEffect('BRIGHTNESS',Number($('matrix-brightness').value));
$('matrix-editor').innerHTML=Array.from({length:64},(_,i)=>`<button type="button" data-pixel="${i}" aria-pressed="false" aria-label="${escapeHTML(t('Fila {row}, columna {col}',{row:Math.floor(i/8)+1,col:i%8+1}))}"></button>`).join('');
$('matrix-editor').onclick=e=>{const button=e.target.closest('[data-pixel]');if(!button||button.disabled||!hasControl())return;const index=Number(button.dataset.pixel);editorRows[Math.floor(index/8)]^=1<<(7-index%8);renderEditor();};
$('matrix-clear').onclick=()=>{editorRows=Array(8).fill(0);renderEditor();};
$('access-menu').onclick=openLogin;
$('startup-retry').onclick=()=>{ $('startup-label').textContent=t('Preparando tu mando…');$('startup-retry').hidden=true;ensureSession().catch(error=>notice(error.message));refreshPublic();};
$('gallery-prev').onclick=()=>stepRobot(-1);$('gallery-next').onclick=()=>stepRobot(1);
$('gallery-dots').onclick=e=>{const b=e.target.closest('[data-select]');if(b)selectRobot(b.dataset.select);};
$('fleet').addEventListener('pointerdown',e=>{if(role!=='ADMIN')swipeStart={x:e.clientX,y:e.clientY,id:e.pointerId};});
$('fleet').addEventListener('pointerup',e=>{if(!swipeStart||e.pointerId!==swipeStart.id)return;const dx=e.clientX-swipeStart.x,dy=e.clientY-swipeStart.y;swipeStart=null;if(Math.abs(dx)>40&&Math.abs(dx)>Math.abs(dy)*1.3){swipeIgnoreUntil=performance.now()+350;stepRobot(dx<0?1:-1);}});
$('fleet').addEventListener('pointercancel',()=>{swipeStart=null;});
$('fleet').addEventListener('keydown',e=>{if(role==='ADMIN')return;if(e.key==='ArrowLeft'||e.key==='ArrowRight'){e.preventDefault();e.stopPropagation();stepRobot(e.key==='ArrowRight'?1:-1);document.querySelector('.fleet-card.selected')?.focus();}});
$('joystick').onpointerdown=e=>{if(e.button!==0||joystickPointer!==null||!hasControl()||!fleet?.robots.find(r=>r.id===owned)?.differential)return;e.preventDefault();joystickPointer=e.pointerId;$('joystick').setPointerCapture(e.pointerId);$('joystick').classList.add('dragging');lastJoystickSend=0;moveJoystick(e);};
$('joystick').onpointermove=e=>{if(e.pointerId===joystickPointer){e.preventDefault();moveJoystick(e);}};
for(const name of ['pointerup','pointercancel','lostpointercapture'])$('joystick').addEventListener(name,e=>{if(e.pointerId===joystickPointer)stopMotion();});
$('joystick').oncontextmenu=e=>e.preventDefault();
$('remote-stop').onclick=()=>stopMotion();
$('remote-lock').onclick=()=>{const id=owned;stopMotion();if(id)send('LOCK',{robot_id:id});};
$('remote-activate').onclick=()=>{if(!user){openLogin('operator');return;}const r=fleet?.robots.find(r=>r.id===selectedRobot);if(!r)return;stopMotion();send(r.owner===user?'UNLOCK':'CLAIM',{robot_id:r.id});};
window.addEventListener('resize',()=>{stopMotion();if(fleet&&role!=='ADMIN')renderGallery(fleet);});
$('language').onchange=()=>{stopMotion();I18N.setLanguage($('language').value);refreshLanguage();};
$('theme-toggle').onclick=()=>{stopMotion();I18N.setTheme(I18N.theme==='dark'?'light':'dark');renderPreferences();};
$('open-admin').onclick=openLogin;$('close-login').onclick=closeLogin;
$('login').addEventListener('click',e=>{if(e.target===$('login'))closeLogin();});
$('login-form').addEventListener('submit',async e=>{
    e.preventDefault();if(loginPending)return;loginPending=true;$('login-error').textContent='';$('login-submit').disabled=true;
    const body={username:$('user').value.trim(),password:$('password').value};
    try{if(owned)await leaveControl();closeControlSocket();await showDashboard(await api('/api/login',body));}catch(error){$('login-error').textContent=error.message;}
    finally{loginPending=false;$('login-submit').disabled=false;}
});
$('logout').onclick=async()=>{stopMotion();try{await api('/api/logout',{});closeControlSocket();user='';role='OBSERVER';await ensureSession();updateIdentity();await refreshPublic();}catch(error){notice(error.message);}};
$('speed').oninput=()=>{$('speed-value').textContent=`${$('speed').value} / 160`;};
$('fleet').onclick=e=>{if(performance.now()<swipeIgnoreUntil)return;const button=e.target.closest('button');if(!button||button.disabled)return;if(button.dataset.select){selectRobot(button.dataset.select);return;}if(button.dataset.login)openLogin('operator');if(button.dataset.claim)send('CLAIM',{robot_id:button.dataset.claim});if(button.dataset.release){if(button.dataset.release===owned)stopMotion();send('RELEASE',{robot_id:button.dataset.release});}};
function startMove(button){if(!hasControl())return;running=null;held={direction:button.dataset.direction,button};button.classList.add('held');send('MOVE',{robot_id:owned,direction:held.direction,speed:Number($('speed').value)});}
all('[data-direction]').forEach(button=>{button.onpointerdown=e=>{if(e.button!==0||held)return;e.preventDefault();button.setPointerCapture(e.pointerId);startMove(button);};for(const name of ['pointerup','pointercancel','lostpointercapture'])button.addEventListener(name,()=>{if(held?.button===button)stopMotion();});button.oncontextmenu=e=>e.preventDefault();});
$('stop').onclick=()=>stopMotion();$('release').onclick=()=>{if(role==='ADMIN'){const id=owned;stopMotion();if(id)send('RELEASE',{robot_id:id});}else leaveControl();};
all('[data-routine]').forEach(button=>button.onclick=()=>{if(!hasControl())return;stopMotion(false);const routine=Number(button.dataset.routine);running={id:routine,started:performance.now()};send('ROUTINE',{robot_id:owned,routine});});
$('stop-all').onclick=()=>{stopMotion(false);send('STOP_ALL');};
$('assign-form').onsubmit=e=>{e.preventDefault();if($('assign-session').value)send('CLAIM',{robot_id:$('assign-robot').value,session_id:Number($('assign-session').value)});};
$('operator-access').addEventListener('change',async e=>{
    const checkbox=e.target,name=checkbox.dataset.operator;if(!name)return;checkbox.disabled=true;$('account-feedback').textContent='';
    try{await api('/api/accounts',{session_id:Number(checkbox.dataset.session),user:name,enabled:checkbox.checked});notice(checkbox.checked?t('Dispositivo habilitado.'):t('Dispositivo bloqueado. Robot liberado.'));}
    catch(error){checkbox.checked=!checkbox.checked;$('account-feedback').textContent=error.message;}
    finally{checkbox.disabled=false;}
});
$('capture').onclick=()=>{if(capturing){capturing=false;$('capture').textContent=t('Registrar mediciones');return;}samples=[];captureStart=performance.now();capturing=true;$('capture').textContent=t('Detener registro');};
$('download').onclick=()=>{if(!samples.length){notice(t('Inicia un registro para recoger mediciones.'));return;}const report={format:'BFCS-measurements-v2',exported_at:new Date().toISOString(),language:I18N.language,theme:I18N.theme,notes:t('El ACK es ida y vuelta, no latencia física. Los huecos de secuencia no miden pérdida exacta. Consulta el origen de cada muestra.'),samples};const url=URL.createObjectURL(new Blob([JSON.stringify(report,null,2)],{type:'application/json'}));const a=document.createElement('a');a.href=url;a.download=`bfcs-measurements-${Date.now()}.json`;a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);};
const keys={ArrowUp:'FORWARD',ArrowDown:'BACKWARD',ArrowLeft:'LEFT',ArrowRight:'RIGHT'};
window.addEventListener('keydown',e=>{if(e.key==='Escape'){closeLogin();return;}if(!$('login').hidden||/INPUT|SELECT|TEXTAREA/.test(e.target.tagName))return;if(/^[1-6]$/.test(e.key)&&!e.repeat&&hasControl()){e.preventDefault();document.querySelector(`[data-routine="${e.key}"]`)?.click();return;}if(/^[0789]$/.test(e.key)&&!e.repeat&&hasControl()){e.preventDefault();sendEffect('SYMBOL',{'7':0,'8':1,'9':2,'0':3}[e.key]);return;}if(role!=='ADMIN'&&(currentView!=='control'||controlTab!=='drive'||e.target.closest?.('.control-tabs,.robot-functions,.robot-selector,.control-screen-heading')))return;if(e.code==='Space'){if(/BUTTON|A/.test(e.target.tagName))return;e.preventDefault();stopMotion();}if(keys[e.key]){e.preventDefault();if(!e.repeat&&!held)startMove(document.querySelector(`[data-direction="${keys[e.key]}"]`));}});
window.addEventListener('keyup',e=>{if(keys[e.key]&&held?.direction===keys[e.key])stopMotion();});
window.addEventListener('blur',()=>stopMotion());
document.addEventListener('visibilitychange',()=>{if(document.hidden){stopMotion();if(ws)ws.close();}else{if(!connectionReplaced)connect().catch(()=>scheduleReconnect());refreshPublic();}});
window.addEventListener('pagehide',()=>{stopMotion();if(ws)ws.close();});window.addEventListener('offline',()=>{stopMotion();if(ws)ws.close();});
setInterval(()=>{if(!controlSocketReady||!ws||ws.readyState!==WebSocket.OPEN)return;if(performance.now()-lastPong>1100){stopMotion();ws.close();return;}send('PING');if(!hasControl()){controlState();return;}if(held?.command==='DRIVE')send('DRIVE',{robot_id:owned,left:held.left,right:held.right});else if(held)send('MOVE',{robot_id:owned,direction:held.direction,speed:Number($('speed').value)});else if(running)send('LEASE',{robot_id:owned});},100);
setInterval(()=>refreshPublic(),1000);
syncRoute();refreshLanguage();refreshPublic();ensureSession().then(me=>{if(me.role==='ADMIN')return showDashboard(me);}).catch(error=>notice(error.message));
