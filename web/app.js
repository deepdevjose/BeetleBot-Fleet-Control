'use strict';
const $=id=>document.getElementById(id), all=selector=>[...document.querySelectorAll(selector)];
const escapeHTML=value=>String(value??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const I18N=window.BFCS_I18N,t=(key,params)=>I18N.translate(key,params);
const errors={DEVICE_BLOCKED:'Este dispositivo está bloqueado. Puedes seguir viendo la flota.',SESSION_CAPACITY:'El acceso está ocupado. Inténtalo de nuevo.',ROBOT_ALREADY_ASSIGNED:'Este robot ya tiene un operador.',ROBOT_UNAVAILABLE:'Robot sin comunicación confirmada.',NOT_ROBOT_OWNER:'No tienes el control de ese robot.',SESSION_EXPIRED:'Tu sesión ha terminado.',INVALID_CREDENTIALS:'Contraseña de administrador incorrecta.',LOGIN_RATE_LIMIT:'Demasiados intentos. Espera un minuto.',AUTH_BUSY:'El acceso está ocupado. Inténtalo de nuevo.',ADMIN_REQUIRED:'Esta acción requiere al administrador.',ALREADY_OWNS_ROBOT:'Libera tu robot antes de solicitar otro.',EXPIRED_COMMAND:'Orden caducada; comprueba la conexión.',REPLAYED_SEQUENCE:'Se rechazó una orden repetida.',ACCOUNT_UPDATE_FAILED:'No se pudo guardar el acceso.',OPERATOR_BLOCKED:'El administrador ha bloqueado este operador. Puedes seguir viendo la flota.',OPERATOR_IN_USE:'Ese operador ya está conectado. Elige otro disponible.',ORIGIN_REJECTED:'Abre el panel desde http://192.168.4.1.',INVALID_HEADERS:'La solicitud no tiene un formato válido.',INVALID_JSON:'No se pudo leer la solicitud.',INVALID_PASSWORD:'Introduce una contraseña de administrador válida.',INVALID_ACCOUNT_UPDATE:'El cambio de acceso no es válido.',AUTH_REQUIRED:'Entra como operador o administrador para controlar.',INVALID_ROBOT:'Robot no válido.',INVALID_COMMAND:'Orden no válida.',INVALID_MOVE:'Movimiento no válido.',UNSUPPORTED_ROUTINE:'El robot no admite esa rutina.',ROUTING_FAILED:'No se pudo enviar la orden al robot.',TELEMETRY_BUSY:'El gateway está ocupado. Espera un momento.',INVALID_MODE:'El modo solicitado no es válido.',INVALID_EFFECT:'El efecto solicitado no es válido.',ROBOT_LOCKED:'Desbloquea el mando para conducir.',FIRMWARE_UPDATE_REQUIRED:'Este robot necesita el firmware del joystick.',DEMO_ROBOT_REQUIRED:'Conecta y detén el robot elegido.',DEMO_CALIBRATION_MISMATCH:'La MAC de las mediciones no coincide con el robot conectado.',DEMO_ACTIVE:"Hay una demo en curso.",DEMO_CALIBRATION_REQUIRED:"Faltan los tiempos medidos de giro.",DEMO_FOUR_ROBOTS_REQUIRED:"Conecta los cuatro robots.",DEMO_UPDATE_REQUIRED:"Actualiza los cuatro robots al firmware de Demo.",DEMO_ROBOTS_BUSY:"Libera y detén los cuatro robots antes de empezar.",DEMO_STOPPED:"Demo detenida.",DEMO_ADMIN_DISCONNECTED:"Demo detenida: se perdió la conexión del administrador.",DEMO_ROBOT_DISCONNECTED:"Demo detenida: un robot perdió la conexión.",DEMO_IR_STOP:"Demo detenida desde el mando IR.",DEMO_WATCHDOG_STOP:"Demo detenida por la protección de movimiento.",DEMO_TIMING_FAULT:"Demo detenida por un retraso de comunicación.",DEMO_ROUTING_FAILED:"Demo detenida: no se pudo enviar una orden.",DEMO_ARM_TIMEOUT:"Los robots no confirmaron la parada inicial.",DEMO_CLEANUP_FAILED:"Los robots están detenidos; el cierre visual no se confirmó."};
let user='',role='OBSERVER',ws=null,sequence=0,offset=0,lastPong=0,lastFleet=0,fleet=null,owned='',held=null,running=null,reconnect=null,noticeTimer=null;
let controlSocketReady=false,connecting=null,claimPending=false,leaving=false,sessionRequest=null,connectionReplaced=false;
let idleEnded=false,lastActivitySent=-1000,midiTracks=[],midiSong=null,midiBusy=false,midiLoading=false,midiTrimIntro=false,midiGeneration=0;
let socketGeneration=0,ownershipRevision=null,lastSnapshotMs=null;
let entryVersion=0,motionVersion=0,motionSuppressed=false,reconnectAttempt=0,effectVersion=0,effectSending=false;
let colorPointer=null,colorHue=220,colorSaturation=.94,colorValue=1,selectedLighting=null;
const effectQueue=new Map();
const requests=new Map();
const demoMotionFields=['turn_left_90_ms','turn_right_90_ms','turn_left_45_ms','turn_right_45_ms','reverse_ms','forward_ms'];
let demoPending=false,demoError='',demoMacSignature='',demoImportMessage='',demoMotionProfiles={};
let demoTestSelected='',demoTestMountedKey='',demoTestPending=false,demoTestAwaiting=null,demoTestError='',demoTestDrafts={};
try{const stored=JSON.parse(localStorage.getItem('bfcs.demo.test.drafts.v1')||'{}');for(const d of Object.values(stored))if(d&&/^BB-00[1-4]$/.test(d.id)&&typeof d.mac==='string'&&/^([0-9a-f]{2}:){5}[0-9a-f]{2}$/i.test(d.mac)&&d.values&&typeof d.values==='object'){d.mac=d.mac.toUpperCase();const values={};for(const key of [...demoMotionFields,'reverse_cm','forward_cm'])values[key]=typeof d.values[key]==='string'?d.values[key].slice(0,20):'';demoTestDrafts[d.mac]={id:d.id,mac:d.mac,values,dirty:!!d.dirty,validated:!!d.validated,origin:d.origin?.id===d.id&&String(d.origin?.mac).toUpperCase()===d.mac?d.origin:null};}}catch{}
try{const saved=JSON.parse(localStorage.getItem('bfcs.demo.motion.profiles.v1')||'{}');for(const profile of Object.values(saved)){const p=normalizeMotionProfile(profile);demoMotionProfiles[p.mac]=p;}}catch{}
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
    const socket=ws;
    try{
        if(socket.bufferedAmount>8192)throw Error('Socket backpressure');
        const n=++sequence;socket.send(JSON.stringify({version:1,sequence:n,at_ms:serverNow(),action,...extra}));
        if(action==='PING'){pending.set(n,performance.now());if(pending.size>20)pending.delete(pending.keys().next().value);}return n;
    }catch{
        controlSocketReady=false;stopMotion(false);settleRequests(Error(t('Se perdió la conexión. Vuelve a la red BeetleBot-Fleet.')));
        try{socket.close();}catch{}
        controlState();scheduleReconnect();return false;
    }
}
function stopMotion(emit=true){const target=owned;++motionVersion;++effectVersion;effectQueue.clear();setEffectStatus('','idle');held=null;running=null;selectedLighting=null;motionSuppressed=true;all('[data-direction]').forEach(b=>b.classList.remove('held'));resetJoystick();resetColorPointer();if(emit&&target)send('STOP',{robot_id:target});}
function hasControl(){return controlSocketReady&&!!user&&!!owned&&!!fleet&&performance.now()-lastFleet<1300&&performance.now()-lastPong<350&&fleet.robots.some(r=>r.id===owned&&r.owner===user&&r.controllable&&!r.locked&&(role==='ADMIN'||(r.id===selectedRobot&&currentView==='control')));}
function controlState(){
    $('stop-all').disabled=!controlSocketReady;
    renderDemo(fleet);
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
    $('logout').hidden=role!=='ADMIN';$('admin-panel').hidden=role!=='ADMIN';$('stop-all').hidden=role!=='ADMIN';$('open-demo').hidden=role!=='ADMIN';
    $('open-admin').hidden=role==='ADMIN';$('access-menu').hidden=role==='ADMIN';
    $('summary-access').textContent=role==='ADMIN'?t('Admin'):t('Público');
    $('summary-access-copy').textContent=t('Controles según tu rol');
}
async function refreshPublic(){
    if(controlSocketReady||publicFetching||document.hidden)return;publicFetching=true;
    const generation=socketGeneration;
    try{
        const d=await api('/api/fleet');
        if(generation===socketGeneration&&!controlSocketReady&&validFleet(d)){
            // Public reads are single-flight. A restarted gateway has a new clock
            // and revision; an old WebSocket barrier must not freeze the gallery.
            ownershipRevision=null;lastSnapshotMs=null;
            if(acceptSnapshot(d)){fleet=d;lastFleet=performance.now();offset=d.server_ms-performance.now();renderFleet(d);link(true,'Supervisión en vivo');}
        }
        $('startup-loader').hidden=true;
    }catch{
        if(!controlSocketReady){link(false,'Sin conexión al gateway');$('startup-label').textContent=t('Conéctate a BeetleBot-Fleet para comenzar.');$('startup-retry').hidden=false;controlState();}
    }finally{publicFetching=false;}
}
function validFleet(data){return !!data&&Number.isInteger(data.server_ms)&&Array.isArray(data.robots)&&data.robots.length===4&&new Set(data.robots.map(r=>r?.id)).size===4&&data.robots.every(r=>r&&/^BB-00[1-4]$/.test(r.id)&&typeof r.owner==='string'&&typeof r.online==='boolean'&&typeof r.controllable==='boolean');}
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
        const expected=sequence+1;
        const timer=setTimeout(()=>{requests.delete(expected);reject(Error(t('El gateway no respondió a tiempo. Comprueba su conexión e inténtalo de nuevo.')));},2500);
        requests.set(expected,{resolve,reject,timer});
        if(!send(action,extra)){clearTimeout(timer);requests.delete(expected);reject(Error(t('Se perdió la conexión. Vuelve a la red BeetleBot-Fleet.')));}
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
        socket.onopen=()=>{if(socket===ws){try{socket.send(JSON.stringify({version:1,action:'AUTH',ticket:me.ws_ticket}));}catch{socket.close();}}};
        socket.onmessage=event=>{
            if(socket!==ws)return;let d;try{d=JSON.parse(event.data);}catch{return;}
            if(!d||typeof d!=='object'||Array.isArray(d))return;
            if(['AUTH_OK','PONG'].includes(d.type)&&!Number.isInteger(d.server_ms))return;
            if(d.type==='AUTH_OK'){
                clearTimeout(timeout);reconnectAttempt=0;$('notice').hidden=true;controlSocketReady=true;offset=d.server_ms-performance.now();lastPong=performance.now();send('PING');resolve();controlState();
            }else if(d.type==='PONG'){
                const now=performance.now(),started=pending.get(d.request);
                if(started!==undefined){wsRtt=now-started;offset=d.server_ms+wsRtt/2-now;pending.delete(d.request);}lastPong=now;link(true,'Control conectado');
            }else if(d.type==='FLEET'){
                if(!validFleet(d))return;
                if(d.control_expired){endIdleControl();return;}
                if(!acceptSnapshot(d))return;
                $('startup-loader').hidden=true;lastFleet=performance.now();fleet=d;renderFleet(d);recordSample(d);
            }else if(d.type==='RESULT'){
                if(typeof d.result!=='string'||!Number.isInteger(d.request))return;
                if(d.result==='SESSION_IDLE'){endIdleControl();return;}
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
            if(socket!==ws)return;ws=null;controlSocketReady=false;ownershipRevision=null;lastSnapshotMs=null;settleRequests(error);stopMotion(false);owned='';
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
    if(document.hidden||!user||connectionReplaced||idleEnded)return;
    const delay=Math.min(5000,400*2**Math.min(reconnectAttempt++,4));
    reconnect=setTimeout(()=>connect().catch(()=>scheduleReconnect()),delay);
}
function closeControlSocket(){
    ++midiGeneration;
    clearTimeout(reconnect);
    ++socketGeneration;
    ++entryVersion;claimPending=false;ownershipRevision=null;lastSnapshotMs=null;
    const socket=ws;ws=null;controlSocketReady=false;stopMotion(false);owned='';
    settleRequests(Error(t('Control finalizado.')));if(socket)socket.close();
}
async function leaveControl(){
    if(leaving)return;
    ++midiGeneration;leaving=true;const robot=owned;stopMotion(false);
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
    const attempt=++entryVersion;claimPending=true;controlState();
    connectionReplaced=false;idleEnded=false;
    try{
        await connect();await claimRobot(robot.id);
        if(attempt!==entryVersion)return;
        if(!controlSocketReady)throw Error(t('Se perdió la conexión. Vuelve a la red BeetleBot-Fleet.'));
        // RESULT carries the gateway's committed ownership revision.
        owned=robot.id;selectedRobot=robot.id;
        const confirmed=fleet?.robots.find(item=>item.id===robot.id);
        if(confirmed){confirmed.owner=user;confirmed.locked=false;}
        setControlTab('drive');location.hash='control/'+robot.id;syncRoute();window.scrollTo?.({top:0,behavior:'instant'});
    }catch(error){if(attempt===entryVersion){notice(error.message);if(!controlSocketReady)scheduleReconnect();await refreshPublic();}}
    finally{if(attempt===entryVersion){claimPending=false;controlState();}}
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
    if(running&&!running.pending&&performance.now()-running.started>750){const robot=d.robots.find(r=>r.id===owned);if(running.mode?robot?.mode!==running.mode:!robot?.routine)running=null;}
    controlState();
    if(role==='ADMIN'&&!previous&&owned&&innerWidth<=750)document.querySelector('.control-panel').scrollIntoView({block:'start'});
    if(role==='ADMIN')renderAdmin(d);
}
const modeLabels={MANUAL:'Mando manual',LINE:'Seguir línea',LIGHT:'Seguir la luz'};
const effectCodes=['COLOR','RAINBOW','CHASE','BLINK','OFF','BEEP','MELODY','SYMBOL','MATRIX','SERVO','BRIGHTNESS','MIDI_BEGIN','MIDI_CHUNK','MIDI_PLAY','ANIMATION','SOUND'];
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
    if(held||(tab==='drive'&&running))stopMotion();controlTab=tab;document.body.setAttribute('data-control-tab',tab);
    all('[data-control-tab]').forEach(b=>{if(b.tagName==='BUTTON')b.setAttribute('aria-pressed',String(b.dataset.controlTab===tab));});
}
function renderRobotFunctions(r,active){
    $('screen-robot').textContent=selectedRobot||'—';const state=r?robotState(r):{key:'Sin conexión',kind:'offline'};
    $('screen-status').textContent=t(state.key);$('screen-status').className=`availability ${state.kind}`;
    $('navigate-control').setAttribute('aria-label',t('Conducir {robot}',{robot:selectedRobot||'—'}));
    $('navigate-control').disabled=claimPending||leaving||!r?.controllable||!!(r?.owner&&r.owner!==user)||performance.now()-lastFleet>1300;
    $('navigate-control').setAttribute('aria-busy',String(claimPending));
    $('navigate-control').textContent=t(claimPending?'Conectando…':r?.owner&&r.owner!==user?'Ocupado':r?.online&&r?.stop_pending?'Liberando…':!r?.controllable?'No disponible':'Conducir');
    $('screen-stop').disabled=!controlSocketReady||!user||r?.owner!==user;
    $('function-access').textContent=active?t('Tu robot, tus funciones.'):t('Desbloquea el robot para activar sus funciones.');
    $('feature-unlock').hidden=active;$('feature-unlock').disabled=$('remote-activate').disabled;
    $('feature-unlock').textContent=t(r?.owner===user&&user?'Desbloquear mando':'Desbloquear robot');
    $('feature-update').hidden=!r?.online||!!((r?.effects||0)&(1<<14));
    const selectedMode=running?.mode||(motionSuppressed?'MANUAL':r?.mode)||'MANUAL';
    $('mode-state').textContent=t(running?.pending?'Activando…':modeLabels[selectedMode]||'Mando manual');
    const names=['LINE','AVOID','FOLLOW','LIGHT'];
    all('[data-mode]').forEach(b=>{b.disabled=!active||!((r?.modes||0)&(1<<names.indexOf(b.dataset.mode)));b.setAttribute('aria-pressed',String(selectedMode===b.dataset.mode));b.setAttribute('aria-busy',String(!!running?.pending&&running.mode===b.dataset.mode));});
    all('[data-effect]').forEach(b=>{b.disabled=!active||!((r?.effects||0)&(1<<effectCodes.indexOf(b.dataset.effect)));if(['COLOR','RAINBOW','CHASE','BLINK','OFF','ANIMATION'].includes(b.dataset.effect))b.setAttribute('aria-pressed',String(selectedLighting===b.dataset.effect+(b.dataset.program||'')));});
    all('[data-routine]').forEach(b=>{b.disabled=!active||!((r?.routines||0)&(1<<(Number(b.dataset.routine)-1)));b.setAttribute('aria-pressed',String(!motionSuppressed&&(running?.id||r?.routine)===Number(b.dataset.routine)));});
    $('auto-speed').disabled=$('light-threshold').disabled=!active||!r?.modes;
    $('rgb-color').disabled=$('buzzer-note').disabled=!active||!r?.effects;
    $('color-value').disabled=!active||!(r?.effects&1);$('color-wheel').setAttribute('aria-disabled',String(!active||!(r?.effects&1)));
    all('[data-color]').forEach(b=>b.disabled=!active||!(r?.effects&1));
    $('control-feedback').textContent=claimPending?t('Conectando…'):!controlSocketReady?t('Reconectando…'):owned&&!active?t(r?.locked?'Desbloquea el mando para conducir.':'Esperando confirmación del robot…'):'';
    if($('effect-status').dataset.message)$('effect-status').textContent=t($('effect-status').dataset.message);
    $('head-angle').disabled=!active||!((r?.effects||0)&(1<<9));$('matrix-brightness').disabled=!active||!((r?.effects||0)&(1<<10));
    const servoLimit=Number.isInteger(r?.servo_limit)?Math.max(0,Math.min(30,r.servo_limit)):30;
    $('head-angle').min=-servoLimit;$('head-angle').max=servoLimit;
    $('head-angle-value').textContent=`${90+Number($('head-angle').value)}°`;
    $('matrix-clear').disabled=!active||!((r?.effects||0)&(1<<8));
    all('[data-pixel]').forEach((button,i)=>{button.disabled=!active||!((r?.effects||0)&(1<<8));button.setAttribute('aria-label',t('Fila {row}, columna {col}',{row:Math.floor(i/8)+1,col:i%8+1}));});
    const midiSupported=!!((r?.effects||0)&(1<<13));
    $('midi-preset').disabled=!active||!midiSupported||midiBusy||midiLoading;
    $('midi-file').disabled=!active||!midiSupported||midiBusy||midiLoading;
    $('midi-track').disabled=!active||!midiTracks.length||midiBusy||midiLoading;
    $('midi-upload').disabled=!active||!midiSupported||!midiSong||midiBusy||midiLoading;
    $('midi-stop').disabled=!active||!midiSupported;
    const data=r?.sensors||{},ready=!!r?.online&&!!data.ready;
    $('sensor-distance').textContent=ready&&Number.isFinite(data.distance_cm)?`${data.distance_cm} cm`:'—';
    $('sensor-ready').textContent=t(!ready?'Esperando al robot':data.servo_settled===false?'Esperando posición estable':data.distance_cm===null?'Sin eco confirmado':'Lectura actual');
    $('sensor-line-left').textContent=ready?t(data.line_left?'Negro':'Blanco'):'—';$('sensor-line-right').textContent=ready?t(data.line_right?'Negro':'Blanco'):'—';
    for(const side of ['left','right']){const value=data['light_'+side]||0;$('sensor-light-'+side).value=ready?value:0;$('sensor-light-'+side+'-value').textContent=ready?String(value):'—';}
    $('sensor-head').textContent=ready&&data.servo_settled!==false?`${90+Number(data.servo_deg||0)}°`:'—';
    $('sensor-ir').textContent=r?.ir_code?'0x'+(Number(r.ir_code)>>>0).toString(16).toUpperCase().padStart(8,'0'):'—';
}
const pause=ms=>new Promise(resolve=>setTimeout(resolve,ms));
async function startAutomatic(kind,value,force=false){
    if(!hasControl())return;
    if(!force&&((kind==='mode'&&running?.mode===value)||(kind==='routine'&&running?.id===value))){stopMotion();controlState();return;}
    stopMotion(false);motionSuppressed=false;
    const robot=owned,version=motionVersion;
    const desired=kind==='mode'?{mode:value}:{id:value};
    running={...desired,pending:true,allowLease:false,started:performance.now()};controlState();
    const action=kind==='mode'?'MODE':'ROUTINE';
    const extra=kind==='mode'?{mode:value,speed:Number($('auto-speed').value)||100,threshold:Number($('light-threshold').value)||3000}:{routine:value};
    try{
        let result;
        for(let attempt=0;attempt<4;++attempt){
            if(version!==motionVersion||owned!==robot||!hasControl())return;
            try{result=await request(action,{robot_id:robot,...extra});break;}
            catch(error){if(error.code!=='ROUTING_FAILED'||attempt===3)throw error;await pause(80);}
        }
        if(version!==motionVersion)return;
        running.allowLease=true;
        const deadline=performance.now()+1800;
        while(version===motionVersion&&owned===robot&&hasControl()&&performance.now()<deadline){
            const reported=fleet?.robots.find(r=>r.id===robot);
            if((kind==='mode'?reported?.mode===value:reported?.routine===value)&&(!result.command_sequence||((reported.ack_sequence-result.command_sequence)|0)>=0)){
                running.pending=false;controlState();return;
            }
            await pause(50);
        }
        if(version===motionVersion)throw Error(t('El robot no confirmó el modo. Vuelve a intentarlo.'));
    }catch(error){if(version===motionVersion){stopMotion();notice(error.message);controlState();}}
}
function startAuto(mode,force=false){if(['LINE','LIGHT'].includes(mode))return startAutomatic('mode',mode,force);}
function startRoutine(id){return startAutomatic('routine',id);}
function sendEffect(effect,value){
    if(!hasControl())return;
    const capability=effectCodes.indexOf(effect),robot=fleet?.robots.find(r=>r.id===owned);
    if(capability<0||!((robot?.effects||0)&(1<<capability))){notice(t('Este efecto no está disponible en este robot.'));return;}
    const body={robot_id:owned,effect,value:0,duration_ms:200};
    if(['COLOR','CHASE','BLINK'].includes(effect))body.value=parseInt($('rgb-color').value.slice(1),16)||0;
    if(effect==='BEEP')body.value=Number($('buzzer-note').value)||262;
    if(value!==undefined)body.value=Number(value);
    if(effect==='MATRIX')body.pixels=editorRows.map(n=>n.toString(16).padStart(2,'0')).join('');
    const lighting=['COLOR','RAINBOW','CHASE','BLINK','OFF','ANIMATION'].includes(effect);
    const key=lighting?'lighting':['BEEP','MELODY','SOUND'].includes(effect)?'sound':effect;
    if(lighting)selectedLighting=effect+(effect==='ANIMATION'?String(body.value>>>24):'');
    effectQueue.set(key,body);controlState();pumpEffects();
}
async function pumpEffects(){
    if(effectSending)return;effectSending=true;const version=effectVersion;
    try{
        while(effectQueue.size&&version===effectVersion&&hasControl()){
            const [key,body]=effectQueue.entries().next().value;
            let sent=false;
            for(let attempt=0;attempt<6&&version===effectVersion&&hasControl();++attempt){
                if(effectQueue.get(key)!==body)break;
                try{await request('EFFECT',body);sent=true;break;}
                catch(error){if(version!==effectVersion)return;if(error.code!=='ROUTING_FAILED'||attempt===5)throw error;await pause(80);}
            }
            if(effectQueue.get(key)===body){effectQueue.delete(key);if(sent)setEffectStatus('Listo','ready');}
            // Keep a bounded gap for the robot ACK; new slider values replace
            // pending values rather than building a queue of old colors.
            await pause(60);
        }
    }catch(error){if(version===effectVersion){effectQueue.clear();setEffectStatus(error.message,'error');notice(error.message);}}
    finally{effectSending=false;if(!hasControl())effectQueue.clear();if(effectQueue.size&&hasControl())pumpEffects();}
}
function setEffectStatus(message,state){$('effect-status').dataset.message=message;$('effect-status').dataset.state=state;$('effect-status').textContent=message?t(message):'';}
function hsvHex(h,s,v){
    const c=v*s,x=c*(1-Math.abs(h/60%2-1)),m=v-c;
    const rgb=h<60?[c,x,0]:h<120?[x,c,0]:h<180?[0,c,x]:h<240?[0,x,c]:h<300?[x,0,c]:[c,0,x];
    return '#'+rgb.map(n=>Math.round((n+m)*255).toString(16).padStart(2,'0')).join('');
}
function syncColor(hex,apply=false,preserveHsv=false){
    if(!/^#[0-9a-f]{6}$/i.test(hex))return;
    $('rgb-color').value=hex;$('color-hex').textContent=hex.toUpperCase();
    const rgb=[1,3,5].map(i=>parseInt(hex.slice(i,i+2),16)/255),max=Math.max(...rgb),min=Math.min(...rgb),delta=max-min;
    if(!preserveHsv){
        colorValue=max;if(max)colorSaturation=delta/max;
        if(delta)colorHue=((max===rgb[0]?(rgb[1]-rgb[2])/delta:max===rgb[1]?(rgb[2]-rgb[0])/delta+2:(rgb[0]-rgb[1])/delta+4)*60+360)%360;
    }
    const radians=(colorHue-90)*Math.PI/180;
    $('color-wheel-cursor').style.left=(50+Math.cos(radians)*colorSaturation*47)+'%';
    $('color-wheel-cursor').style.top=(50+Math.sin(radians)*colorSaturation*47)+'%';
    $('color-wheel-cursor').style.background=hex;
    $('color-value').value=Math.round(colorValue*100);
    $('color-wheel').setAttribute('aria-valuenow',String(Math.round(colorHue)));
    $('color-wheel').setAttribute('aria-valuetext',hex.toUpperCase());
    all('[data-color]').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.color.toLowerCase()===hex.toLowerCase())));
    if(apply){setEffectStatus('Enviando color…','sending');sendEffect('COLOR',parseInt(hex.slice(1),16));}
}
function wheelColor(event){
    if(!hasControl())return;
    const rect=$('color-wheel').getBoundingClientRect(),x=event.clientX-rect.left-rect.width/2,y=event.clientY-rect.top-rect.height/2;
    colorHue=(Math.atan2(y,x)*180/Math.PI+450)%360;
    colorSaturation=Math.min(1,Math.hypot(x,y)/(rect.width*.47));
    if(!colorValue)colorValue=1;
    syncColor(hsvHex(colorHue,colorSaturation,colorValue),true,true);
}
function resetColorPointer(){
    const pointer=colorPointer;colorPointer=null;
    if(pointer!==null){try{if($('color-wheel').hasPointerCapture?.(pointer))$('color-wheel').releasePointerCapture(pointer);}catch{}}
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
    const pointer=joystickPointer;joystickPointer=null;
    if(pointer!==null){try{if($('joystick').hasPointerCapture?.(pointer))$('joystick').releasePointerCapture(pointer);}catch{}}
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
function normalizeMotionProfile(record){
    if(!record||typeof record!=='object'||!/^BB-00[1-4]$/.test(record.id)||typeof record.mac!=='string'||!/^([0-9a-f]{2}:){5}[0-9a-f]{2}$/i.test(record.mac)||record.speed_turn!==90||record.speed_linear!==80)throw Error(t('El informe no contiene una identidad y velocidades compatibles.'));
    const profile={id:record.id,mac:record.mac.toUpperCase(),speed_turn:90,speed_linear:80,samples:[],provisional:record.provisional===true};
    for(const key of ['source','source_robot','copied_from','source_mac'])if(typeof record[key]==='string')profile[key]=record[key].slice(0,100);
    if(profile.provisional&&!profile.copied_from&&/^BB-00[1-4]$/.test(profile.source_robot||''))profile.copied_from=profile.source_robot;
    for(const key of demoMotionFields){const value=record[key]??null;if(value!==null&&(!Number.isInteger(value)||value<100||value>6000))throw Error(t('Los tiempos medidos deben estar entre 100 y 6000 ms.'));profile[key]=value;}
    for(const key of ['reverse_cm','forward_cm']){const value=record[key]??null;if(value!==null&&(typeof value!=='number'||!Number.isFinite(value)||value<=0||value>10000))throw Error(t('Las distancias medidas deben ser positivas.'));profile[key]=value;}
    return profile;
}
function completeMotionProfile(profile){return !!profile&&demoMotionFields.every(key=>Number.isInteger(profile[key]));}
function measuredProfiles(robots){return robots.map(robot=>{const p=demoMotionProfiles[String(robot.mac||'').toUpperCase()];return p?.id===robot.id?p:null;});}
function importMotionReports(reports,options={}){
    if(!Array.isArray(reports)||!reports.length)throw Error(t('Selecciona un informe de calibración JSON.'));
    const next={...demoMotionProfiles};let count=0,preserved=0;
    for(const report of reports){
        if(!report||report.format!=='BFCS-motion-calibration-v1'||!Array.isArray(report.robots)||!report.robots.length||report.robots.length>4)throw Error(t('Formato de calibración no compatible.'));
        const ids=new Set();
        for(const record of report.robots){
            const p=normalizeMotionProfile(record);if(ids.has(p.id))throw Error(t('El informe contiene robots duplicados.'));ids.add(p.id);
            const actual=fleet?.robots.find(r=>r.id===p.id);
            if(actual?.online&&actual.mac&&actual.mac.toUpperCase()!==p.mac)throw Error(t('La MAC de las mediciones no coincide con el robot conectado.'));
            // A report from another USB port never changes identity. Profiles are
            // selected only by the physical MAC announced by the gateway.
            const previous=next[p.mac];
            if(options.preserveMeasured&&previous?.id===p.id&&!previous.provisional&&completeMotionProfile(previous)){++preserved;continue;}
            if(previous?.id===p.id)for(const key of [...demoMotionFields,'reverse_cm','forward_cm'])if(p[key]===null){
                p[key]=previous[key]??null;
                // A partial independent report cannot relabel inherited trial
                // numbers as independently measured. A complete measured report
                // can replace the provisional profile normally.
                if(p[key]!==null&&previous.provisional){p.provisional=true;for(const meta of ['source','source_robot','copied_from','source_mac'])if(previous[meta])p[meta]=previous[meta];}
            }
            next[p.mac]=p;++count;
        }
    }
    demoMotionProfiles=next;
    try{localStorage.setItem('bfcs.demo.motion.profiles.v1',JSON.stringify(next));localStorage.setItem('bfcs.demo.motion.source','measured');}catch{}
    $('demo-calibration-source').value='measured';demoError='';
    demoImportMessage=t('Informes importados: {n}. Las casillas sin medir permanecen pendientes.',{n:count})+(preserved?' '+t('Perfiles medidos conservados: {n}.',{n:preserved}):'');
    renderDemo(fleet);return count;
}
function demoPresetAvailable(){return window.BFCS_MOTION_PRESET?.format==='BFCS-motion-calibration-v1'&&Array.isArray(window.BFCS_MOTION_PRESET.robots)&&window.BFCS_MOTION_PRESET.robots.length>0;}
function loadDemoPreset(){
    if(role!=='ADMIN'||demoPending||fleet?.demo?.active||!demoPresetAvailable())return;
    try{importMotionReports([window.BFCS_MOTION_PRESET],{preserveMeasured:true});}
    catch(error){demoImportMessage=error.message;notice(error.message);renderDemo(fleet);}
}
function motionProfileProvenance(profile){
    if(!profile)return '';
    if(profile.provisional)return /^BB-00[1-4]$/.test(profile.copied_from||'')?t('Prueba: copiado de {robot}',{robot:profile.copied_from}):t('Perfil de prueba');
    return demoMotionFields.some(key=>Number.isInteger(profile[key]))?t('Medido'):'';
}
function measuredDemoPayload(robots){
    const profiles=measuredProfiles(robots);
    if(robots.length!==4||profiles.some(p=>!completeMotionProfile(p)))throw Error(t('Faltan mediciones de 45°, 90° o recorridos para las cuatro placas.'));
    return {motion_ms:profiles.flatMap(p=>demoMotionFields.map(key=>p[key])),robot_macs:robots.map(r=>r.mac)};
}
function renderMotionProfiles(robots){
    const profiles=measuredProfiles(robots);
    const ms=value=>Number.isInteger(value)?String(value):'—';
    const distance=(p,side)=>Number.isInteger(p?.[side+'_ms'])?(p[side+'_cm']>0?`${p[side+'_cm']} cm / `:'')+`${p[side+'_ms']} ms`:'—';
    const rows=robots.map((r,i)=>{const p=profiles[i];return `<tr><td>${escapeHTML(r.id)}<small>${escapeHTML(r.mac||'—')}</small></td><td>${ms(p?.turn_left_45_ms)} / ${ms(p?.turn_right_45_ms)}</td><td>${ms(p?.turn_left_90_ms)} / ${ms(p?.turn_right_90_ms)}</td><td>${distance(p,'reverse')}</td><td>${distance(p,'forward')}</td><td>${escapeHTML(t(completeMotionProfile(p)?'Listo':'Pendiente'))}<small>${escapeHTML(motionProfileProvenance(p))}</small></td></tr>`;}).join('');
    if($('demo-measurements').innerHTML!==rows)$('demo-measurements').innerHTML=rows;
    $('demo-import-status').textContent=demoImportMessage;
}
function demoTurnValues(){
    return [1,2,3,4].flatMap(n=>['left','right'].map(side=>Number($(`demo-turn-${n}-${side}`).value)));
}
function demoReady(robot){
    const mask=(1<<5)|(1<<8)|(1<<10)|(1<<14);
    return !!robot?.online&&!!robot.controllable&&!!robot.demo_ready&&!!robot.differential&&((robot.effects||0)&mask)===mask&&!robot.owner&&!robot.locked&&robot.movement==='STOP'&&(!robot.mode||robot.mode==='MANUAL')&&!robot.routine&&!robot.midi_playing;
}
const demoTestSteps={REVERSE:'Reversa',PARTNERS:'Giro hacia la pareja',PARTNER_HELLO:'Saludo por parejas',FRONT:'Volver al frente',AUDIENCE_HELLO:'Saludo al público',SOLO:'Solo del robot',HOME:'Avance',ANIMATIONS:'Luces y sonidos',SEQUENCE:'Secuencia individual completa',LEFT_45:'Izquierda 45°',RIGHT_45:'Derecha 45°',LEFT_90:'Izquierda 90°',RIGHT_90:'Derecha 90°'};
function demoTestKey(robot){return robot&&typeof robot.mac==='string'&&/^([0-9a-f]{2}:){5}[0-9a-f]{2}$/i.test(robot.mac)?robot.mac.toUpperCase():'';}
function demoTestLocked(){return !!fleet?.demo?.active||demoPending||demoTestPending||!!demoTestAwaiting;}
function persistDemoTestDrafts(){try{localStorage.setItem('bfcs.demo.test.drafts.v1',JSON.stringify(demoTestDrafts));}catch{}}
function createDemoTestDraft(robot){
    const mac=demoTestKey(robot),saved=demoMotionProfiles[mac],profile=saved?.id===robot.id?saved:null;
    const values={};for(const key of [...demoMotionFields,'reverse_cm','forward_cm'])values[key]=profile?.[key]===null||profile?.[key]===undefined?'':String(profile[key]);
    return {id:robot.id,mac,values,validated:false,dirty:false,origin:profile?JSON.parse(JSON.stringify(profile)):null};
}
function selectedDemoTestContext(){
    const robot=fleet?.robots.find(r=>r.id===demoTestSelected),mac=demoTestKey(robot),draft=demoTestDrafts[mac];
    return robot&&mac&&draft?.id===robot.id&&demoTestMountedKey===mac?{robot,mac,draft}:null;
}
function demoTestValues(draft){return demoMotionFields.map(key=>Number(draft?.values?.[key]));}
function validDemoTestTimes(draft){return !!draft&&demoTestValues(draft).every(v=>Number.isInteger(v)&&v>=100&&v<=6000);}
function demoTestDistances(draft){
    const result={};for(const key of ['reverse_cm','forward_cm']){const text=String(draft.values[key]??'').trim();const value=text===''?null:Number(text);if(value!==null&&(!Number.isFinite(value)||value<=0||value>10000))return null;result[key]=value;}return result;
}
function demoTestOtherRobotsClear(robots,selected){return !robots.some(r=>r.id!==selected&&r.online&&(r.movement!=='STOP'||r.routine||r.mode&&r.mode!=='MANUAL'||r.midi_playing));}
function renderDemoTest(d){
    if(!$('demo-test-robot'))return;
    const robots=d?.robots||[],state=d?.demo||{};
    $('demo-test-panel').classList.toggle('test-running',!!(state.test&&state.active)||demoTestPending||!!demoTestAwaiting);
    if(demoTestAwaiting&&(state.active||Number.isInteger(d?.server_ms)&&diff(d.server_ms,demoTestAwaiting.ack_ms)<0x80000000||performance.now()-demoTestAwaiting.at>2500))demoTestAwaiting=null;
    const locked=!!state.active||demoPending||demoTestPending||!!demoTestAwaiting;
    if(!robots.some(r=>r.id===demoTestSelected)&&!locked)demoTestSelected=(robots.find(r=>r.online)||robots[0])?.id||'';
    const options=robots.map(r=>`<option value="${escapeHTML(r.id)}">${escapeHTML(r.id)} · ${escapeHTML(t(r.online?'Conectado':'Desconectado'))}</option>`).join('');
    if($('demo-test-robot').innerHTML!==options)$('demo-test-robot').innerHTML=options;
    $('demo-test-robot').value=demoTestSelected;
    const robot=robots.find(r=>r.id===demoTestSelected),mac=demoTestKey(robot);
    if(mac&&(!demoTestDrafts[mac]||demoTestDrafts[mac].id!==robot.id))demoTestDrafts[mac]=createDemoTestDraft(robot);
    const draft=mac?demoTestDrafts[mac]:null;
    if(mac!==demoTestMountedKey){
        demoTestMountedKey=mac;
        for(const key of [...demoMotionFields,'reverse_cm','forward_cm'])$('demo-test-'+key).value=draft?.values?.[key]??'';
        $('demo-test-validated').checked=!!draft?.validated;
    }
    const editable=role==='ADMIN'&&!locked&&!!mac,valid=validDemoTestTimes(draft),ready=demoReady(robot)&&Number(robot?.demo_version)>=2,othersClear=demoTestOtherRobotsClear(robots,demoTestSelected);
    $('demo-test-robot').disabled=role!=='ADMIN'||locked;
    $('demo-test-motion').disabled=role!=='ADMIN'||locked;
    for(const key of [...demoMotionFields,'reverse_cm','forward_cm'])$('demo-test-'+key).disabled=!editable;
    all('[data-demo-test-adjust]').forEach(button=>{const value=Number(draft?.values?.[button.dataset.demoTestAdjust]);button.disabled=!editable||!Number.isInteger(value)||value<100||value>6000;});
    $('demo-test-validated').disabled=!editable||!valid;
    const saved=mac?demoMotionProfiles[mac]:null;
    $('demo-test-load').disabled=!editable||saved?.id!==robot?.id;
    $('demo-test-save').disabled=!editable||!valid||!demoTestDistances(draft)||!draft?.dirty;
    $('demo-test-export').disabled=role!=='ADMIN'||!saved||saved.id!==robot?.id;
    $('demo-test-export-all').disabled=role!=='ADMIN'||!measuredProfiles(robots).some(Boolean);
    const motion=!!$('demo-test-motion').checked,supported=state.test_supported===true;
    all('[data-demo-test-step]').forEach(button=>{button.disabled=role!=='ADMIN'||!controlSocketReady||locked||!ready||!othersClear||!supported||(button.dataset.demoTestStep!=='ANIMATIONS'&&motion&&!valid);});
    $('demo-test-stop').disabled=role!=='ADMIN'||!controlSocketReady||(!state.active&&!demoTestPending&&!demoTestAwaiting);
    $('demo-test-identity').textContent=robot?`${robot.id} · ${mac||t('Identidad pendiente')}`:t('Selecciona un robot');
    $('demo-test-draft-status').textContent=draft?.dirty?t('Borrador sin guardar'):saved&&saved.id===robot?.id?motionProfileProvenance(saved):t('Sin perfil guardado');
    $('demo-test-progress').value=state.test&&state.active?state.progress||0:0;
    $('demo-test-running').textContent=state.active?(state.test?t('Prueba de {robot}: {phase}',{robot:state.robot_id||'—',phase:t(state.phase||demoTestSteps[state.step]||'Preparando robots')}):t('Demo de flota en curso.')):demoTestPending||demoTestAwaiting?t('Preparando prueba…'):t('Lista');
    const testErrors={DEMO_ROBOTS_BUSY:'Detén los demás robots que estén en movimiento.',DEMO_UPDATE_REQUIRED:'Actualiza este robot al firmware de Demo.'};
    const result=state.result&&state.result!=='OK'&&state.result!=='DEMO_COMPLETE'?testErrors[state.result]||errors[state.result]||state.result:'';
    const hint=!supported?'Actualiza el gateway para usar Demo test.':!robot?.online?'Conecta el robot seleccionado.':!mac?'Esperando la identidad de esta placa.':Number(robot.demo_version)<2||!robot.demo_ready?'Actualiza este robot al firmware de Demo.':!ready?'Libera y detén el robot seleccionado.':!othersClear?'Detén los demás robots que estén en movimiento.':motion&&!valid?'Completa los seis tiempos antes de probar movimiento.':motion?'Prueba preparada con movimiento.':'Prueba preparada sin mover las ruedas.';
    $('demo-test-feedback').textContent=t(demoTestError||(!locked?result||hint:''));
}
function selectDemoTestRobot(id){
    if(role!=='ADMIN'||demoTestLocked())return;
    if(!fleet?.robots.some(r=>r.id===id))return;
    demoTestSelected=id;demoTestError='';renderDemoTest(fleet);
}
function editDemoTestDraft(key,value){
    if(role!=='ADMIN'||demoTestLocked()||![...demoMotionFields,'reverse_cm','forward_cm'].includes(key))return;
    const context=selectedDemoTestContext();if(!context)return;
    const draft=context.draft;if(draft.values[key]===String(value))return;
    draft.values[key]=String(value).slice(0,20);draft.dirty=true;draft.validated=false;$('demo-test-validated').checked=false;demoTestError='';persistDemoTestDrafts();renderDemoTest(fleet);
}
function adjustDemoTestTiming(key,change){
    if(role!=='ADMIN'||demoTestLocked()||!demoMotionFields.includes(key)||![-10,-1,1,10].includes(change))return;
    const context=selectedDemoTestContext();if(!context)return;
    const value=Number(context.draft.values[key]);if(!Number.isInteger(value)||value<100||value>6000)return;
    const next=Math.max(100,Math.min(6000,value+change));if(next===value)return;
    $('demo-test-'+key).value=String(next);editDemoTestDraft(key,next);
}
function reloadDemoTestProfile(){
    if(role!=='ADMIN'||demoTestLocked())return;
    const context=selectedDemoTestContext();if(!context||demoMotionProfiles[context.mac]?.id!==context.robot.id)return;
    demoTestDrafts[context.mac]=createDemoTestDraft(context.robot);demoTestMountedKey='';demoTestError='';persistDemoTestDrafts();renderDemoTest(fleet);
}
function saveDemoTestProfile(){
    if(role!=='ADMIN'||demoTestLocked())return;
    const context=selectedDemoTestContext();if(!context||!validDemoTestTimes(context.draft))return;
    const {draft,mac,robot}=context,distances=demoTestDistances(draft);if(!distances)return;
    const record={id:robot.id,mac,speed_turn:90,speed_linear:80,source:'admin_demo_test',provisional:!draft.validated,...distances};
    demoMotionFields.forEach((key,i)=>record[key]=demoTestValues(draft)[i]);
    if(record.provisional&&draft.origin?.provisional)for(const key of ['source_robot','copied_from','source_mac'])if(draft.origin[key])record[key]=draft.origin[key];
    const profile=normalizeMotionProfile(record);demoMotionProfiles={...demoMotionProfiles,[mac]:profile};
    try{localStorage.setItem('bfcs.demo.motion.profiles.v1',JSON.stringify(demoMotionProfiles));localStorage.setItem('bfcs.demo.motion.source','measured');}catch{}
    draft.origin=profile;draft.dirty=false;persistDemoTestDrafts();$('demo-calibration-source').value='measured';demoTestError='';demoImportMessage=t('Perfil guardado para {robot}. La flota usará estos tiempos.',{robot:robot.id});renderDemo(fleet);
}
function demoTestReport(allProfiles=false){
    const context=selectedDemoTestContext(),saved=context?demoMotionProfiles[context.mac]:null;
    const robots=allProfiles?measuredProfiles(fleet?.robots||[]).filter(Boolean):saved&&context&&saved.id===context.robot.id?[saved]:[];
    return {format:'BFCS-motion-calibration-v1',robots:JSON.parse(JSON.stringify(robots))};
}
function exportDemoTestProfiles(allProfiles=false){
    if(role!=='ADMIN')return;
    const report=demoTestReport(allProfiles);if(!report.robots.length)return;
    const url=URL.createObjectURL(new Blob([JSON.stringify(report,null,2)],{type:'application/json'})),a=document.createElement('a');a.href=url;a.download=allProfiles?'BeetleBot-perfiles-demo.json':`${report.robots[0].id}-perfil-demo.json`;a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);
}
async function startDemoTest(step){
    if(role!=='ADMIN'||demoTestLocked()||!Object.hasOwn(demoTestSteps,step)||!controlSocketReady)return;
    const context=selectedDemoTestContext();
    if(!context){demoTestError='La placa cambió. Revisa sus datos antes de probar.';renderDemoTest(fleet);return;}
    const {robot,mac,draft}=context,motion=step==='ANIMATIONS'?false:!!$('demo-test-motion').checked;
    if(!fleet?.demo?.test_supported||!demoReady(robot)||Number(robot.demo_version)<2||!demoTestOtherRobotsClear(fleet.robots,robot.id)||(motion&&!validDemoTestTimes(draft)))return;
    demoTestPending=true;demoTestError='';renderDemo(fleet);
    try{
        const result=await request('DEMO_TEST_START',{robot_id:robot.id,robot_mac:mac,step,motion,...(motion?{motion_ms:demoTestValues(draft)}:{})});
        demoTestAwaiting={ack_ms:Number.isInteger(result.server_ms)?result.server_ms:0,at:performance.now()};
    }catch(error){demoTestAwaiting=null;demoTestError=error.code==='DEMO_ROBOTS_BUSY'?t('Detén los demás robots que estén en movimiento.'):error.code==='DEMO_UPDATE_REQUIRED'?t('Actualiza este robot al firmware de Demo.'):error.message;notice(demoTestError);}
    finally{demoTestPending=false;renderDemo(fleet);}
}
function renderDemo(d){
    if(!$('demo-start'))return;
    const state=d?.demo||{},active=!!state.active,robots=d?.robots||[],motion=!!$('demo-motion').checked,busy=demoPending||demoTestPending||!!demoTestAwaiting;
    const signature=robots.map(r=>r.mac||r.id).join('|');
    if(signature&&signature!==demoMacSignature){
        demoMacSignature=signature;
        robots.forEach((r,i)=>{
            let saved=[];try{saved=JSON.parse(localStorage.getItem('bfcs.demo.turn.'+r.mac)||'[]');}catch{}
            if(!Array.isArray(saved))saved=[];
            for(const [j,side] of ['left','right'].entries())$(`demo-turn-${i+1}-${side}`).value=r.mac&&Number.isInteger(saved[j])?String(saved[j]):'';
        });
    }
    const motionCompatible=robots.length===4&&robots.every(r=>Number(r.demo_version)>=2);
    const times=demoTurnValues(),measured=$('demo-calibration-source').value==='measured',profiles=measuredProfiles(robots),calibrated=measured?robots.length===4&&profiles.every(completeMotionProfile):times.every(v=>Number.isInteger(v)&&v>=100&&v<=6000);
    renderMotionProfiles(robots);
    $('demo-manual-calibration').hidden=measured;
    $('demo-calibration').hidden=!motion;
    $('demo-motion').disabled=active||busy;
    $('demo-load-preset').hidden=!demoPresetAvailable();
    $('demo-load-preset').disabled=role!=='ADMIN'||active||busy||!demoPresetAvailable();
    $('demo-calibration-source').disabled=$('demo-import').disabled=$('demo-clear-profiles').disabled=role!=='ADMIN'||active||busy;
    all('[data-demo-turn]').forEach(input=>input.disabled=active||busy);
    $('demo-start').disabled=role!=='ADMIN'||!controlSocketReady||busy||active||!d?.demo||robots.length!==4||!robots.every(demoReady)||(motion&&(!calibrated||!motionCompatible));
    $('demo-start').setAttribute('aria-busy',String(demoPending));
    $('demo-stop').disabled=role!=='ADMIN'||!controlSocketReady||!active;
    $('demo-progress').value=state.progress||0;
    $('demo-phase').textContent=t(state.phase||'Lista');
    const symbols=['I','O','T','♥'];
    $('demo-robots').innerHTML=robots.map((r,i)=>{
        const message=active&&(!state.test||state.robot_id===r.id)?(state.test?'En Demo test':'En demo'):active&&state.test&&r.online?'En espera':!r.online?'Desconectado':!r.demo_ready||(motion&&Number(r.demo_version||0)<2)?'Actualizar firmware':!demoReady(r)?'Ocupado':'Listo';
        return `<div class="demo-unit demo-unit-${i+1} ${demoReady(r)?'ready':''}"><strong>${symbols[i]}</strong><span>${escapeHTML(r.id)}</span><small>${escapeHTML(t(message))}</small></div>`;
    }).join('');
    const readiness=!d?.demo?'Actualiza el gateway para usar Demo.':robots.length!==4||robots.some(r=>!r.online)?'Conecta los cuatro robots.':robots.some(r=>!r.demo_ready)||(motion&&!motionCompatible)?'Actualiza los cuatro robots al firmware de Demo.':!active&&!robots.every(demoReady)?'Libera y detén los cuatro robots antes de empezar.':motion&&!calibrated?(measured?'Faltan mediciones de 45°, 90° o recorridos para las cuatro placas.':'Faltan los tiempos medidos de giro.'):motion?'Coreografía con movimiento preparada.':'Luces y música preparadas; las ruedas permanecen paradas.';
    const result=state.result&&state.result!=='OK'&&state.result!=='DEMO_COMPLETE'?errors[state.result]||state.result:'';
    $('demo-feedback').textContent=t(demoError||(active?'Demo en curso.':result||readiness));
    $('demo-feedback').className='feedback'+(demoError||result?' demo-error':'');
    renderDemoTest(d);
}
async function startDemo(){
    if(role!=='ADMIN'||$('demo-start').disabled)return;
    demoPending=true;demoError='';renderDemo(fleet);
    const motion=!!$('demo-motion').checked,times=demoTurnValues(),measured=$('demo-calibration-source').value==='measured';
    try{
        await request('DEMO_START',{motion,...(motion?(measured?measuredDemoPayload(fleet.robots):{turn_ms:times}):{})});
        if(motion&&!measured)for(let i=0;i<4;++i){const mac=fleet?.robots[i]?.mac;if(mac)try{localStorage.setItem('bfcs.demo.turn.'+mac,JSON.stringify(times.slice(i*2,i*2+2)));}catch{}}
    }catch(error){demoError=error.message;notice(error.message);}
    finally{demoPending=false;renderDemo(fleet);}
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
function endIdleControl(){
    idleEnded=true;++midiGeneration;closeControlSocket();user='';role='OBSERVER';
    currentView='gallery';document.body.setAttribute('data-view','gallery');history.replaceState(null,'',location.pathname+location.search);
    updateIdentity();controlState();refreshPublic();notice(t('Sesión cerrada por inactividad. Tu robot ya está libre.'));
}
function userActivity(event){
    if(!event.isTrusted||!owned||!controlSocketReady||performance.now()-lastActivitySent<1000)return;
    if(event.type==='pointermove'&&!event.buttons)return;
    lastActivitySent=performance.now();send('ACTIVITY');
}
for(const event of ['pointerdown','pointermove','keydown','input','change','click'])document.addEventListener(event,userActivity,{capture:true,passive:true});
function chooseMidiTrack(){
    const track=midiTracks[Number($('midi-track').value)];midiSong=null;
    if(track){try{midiSong=window.BFCS_MIDI.convert(track);
        if(midiTrimIntro){while(midiSong.notes.length&&midiSong.notes[0][0]===0)midiSong.durationMs-=midiSong.notes.shift()[1];}
        $('midi-info').textContent=t('{notes} notas · {seconds} s',{notes:midiSong.notes.length,seconds:Math.round(midiSong.durationMs/1000)})+(midiSong.limited?' · '+t('Recortado al límite del robot'):'');}catch(error){$('midi-status').textContent=t(error.message);}}
    controlState();
}
function loadMidi(buffer,title,preferredChannel=null,trimIntro=false){
    midiTracks=[];midiSong=null;midiTrimIntro=trimIntro;$('midi-status').textContent='';
    const parsed=window.BFCS_MIDI.parse(buffer);midiTracks=parsed.tracks;
    $('midi-title').textContent=title;
    $('midi-track').innerHTML=midiTracks.map((track,i)=>`<option value="${i}">${escapeHTML(track.name||t('Pista {n}',{n:track.track}))} · ${t('Canal {n}',{n:track.channel})} · ${track.notes}</option>`).join('');
    const preferred=midiTracks.findIndex(track=>track.channel===preferredChannel);
    $('midi-track').value=String(preferred>=0?preferred:midiTracks.reduce((best,track,i)=>track.notes>midiTracks[best].notes?i:best,0));chooseMidiTrack();
}
function midiLoadFailed(error){
    midiTracks=[];midiSong=null;$('midi-track').innerHTML='';$('midi-info').textContent='';$('midi-title').textContent='';$('midi-status').textContent=t(error.message);controlState();
}
$('midi-file').onchange=async()=>{
    const file=$('midi-file').files?.[0];if(!file||midiBusy||midiLoading)return;
    const generation=++midiGeneration;midiLoading=true;controlState();
    try{
        if(file.size>1048576)throw Error('El archivo MIDI supera 1 MB.');
        const buffer=await file.arrayBuffer();
        if(generation!==midiGeneration)throw Error('Carga MIDI cancelada.');
        loadMidi(buffer,file.name);
    }catch(error){midiLoadFailed(error);}
    finally{midiLoading=false;controlState();}
};
$('midi-preset').onclick=async()=>{
    if(!hasControl()||midiBusy||midiLoading)return;
    const robot=owned,generation=++midiGeneration,controller=new AbortController();
    const timeout=setTimeout(()=>controller.abort(),8000);let loaded=false;
    midiLoading=true;controlState();$('midi-status').textContent=t('Preparando Thriller…');
    try{
        const response=await fetch('/assets/music/thriller.mid',{cache:'no-store',signal:controller.signal});
        if(!response.ok)throw Error('No se pudo abrir la canción incluida.');
        const buffer=await response.arrayBuffer();
        if(generation!==midiGeneration||owned!==robot||!hasControl())throw Error('Carga MIDI cancelada.');
        loadMidi(buffer,'Thriller · Michael Jackson',4,true);$('midi-file').value='';loaded=true;
    }catch(error){midiLoadFailed(error.name==='AbortError'?Error('No se pudo abrir la canción incluida.'):error);}
    finally{clearTimeout(timeout);midiLoading=false;controlState();}
    if(loaded)await playMidi();
};
$('midi-track').onchange=chooseMidiTrack;
const midiPause=ms=>new Promise(resolve=>setTimeout(resolve,ms));
async function midiStep(robot,generation,body,confirmed){
    const start=performance.now();
    while(performance.now()-start<7000){
        if(generation!==midiGeneration||!hasControl()||owned!==robot)throw Error('Carga MIDI cancelada.');
        let result;
        try{result=await request('EFFECT',{robot_id:robot,...body});}catch(error){if(error.code!=='ROUTING_FAILED')throw error;await midiPause(100);continue;}
        const deadline=performance.now()+1500;
        while(performance.now()<deadline){
            if(generation!==midiGeneration||!hasControl()||owned!==robot)throw Error('Carga MIDI cancelada.');
            const state=fleet?.robots.find(r=>r.id===robot);
            if(state&&((state.ack_sequence-result.command_sequence)|0)>=0&&confirmed(state))return;
            await midiPause(75);
        }
    }
    throw Error('El robot no confirmó la carga MIDI.');
}
async function playMidi(){
    if(!hasControl()||!midiSong||midiBusy)return;
    const robot=owned,song=midiSong,generation=++midiGeneration;midiBusy=true;controlState();
    $('midi-progress').hidden=false;$('midi-progress').max=song.notes.length;$('midi-progress').value=0;$('midi-status').textContent=t('Cargando música en el robot…');
    try{
        stopMotion(false);await request('STOP',{robot_id:robot});
        const stopDeadline=performance.now()+2500;
        while(!hasControl()&&performance.now()<stopDeadline&&owned===robot&&generation===midiGeneration)await midiPause(75);
        await midiStep(robot,generation,{effect:'MIDI_BEGIN',value:song.notes.length},r=>r.midi_count===song.notes.length&&r.midi_received===0);
        for(let offset=0;offset<song.notes.length;offset+=16){
            const chunk=song.notes.slice(offset,offset+16),end=offset+chunk.length;
            await midiStep(robot,generation,{effect:'MIDI_CHUNK',value:offset,duration_ms:chunk.length,notes:window.BFCS_MIDI.pack(chunk)},r=>r.midi_received>=end);
            $('midi-progress').value=end;
        }
        await midiStep(robot,generation,{effect:'MIDI_PLAY',value:0},r=>r.midi_playing===true);
        $('midi-status').textContent=t('Conservas el control del robot durante la reproducción.');
    }catch(error){$('midi-status').textContent=t(error.message);}
    finally{midiBusy=false;$('midi-progress').hidden=true;controlState();}
};
$('midi-upload').onclick=playMidi;
$('midi-stop').onclick=()=>{++midiGeneration;stopMotion();$('midi-status').textContent=t('Música detenida.');};
$('navigate-control').onclick=driveSelectedRobot;
$('back-to-robots').onclick=()=>leaveControl();
window.addEventListener('hashchange',syncRoute);
all('button[data-control-tab]').forEach(button=>button.onclick=()=>setControlTab(button.dataset.controlTab));
$('screen-stop').onclick=()=>stopMotion();$('feature-unlock').onclick=()=>$('remote-activate').onclick();
all('[data-mode]').forEach(button=>button.onclick=()=>startAuto(button.dataset.mode));
all('[data-effect]').forEach(button=>button.onclick=()=>sendEffect(button.dataset.effect,button.dataset.program?Number(button.dataset.program)*0x1000000+parseInt($('rgb-color').value.slice(1),16):button.dataset.value));
$('rgb-color').oninput=()=>syncColor($('rgb-color').value,true);
$('color-value').oninput=()=>{colorValue=Number($('color-value').value)/100;syncColor(hsvHex(colorHue,colorSaturation,colorValue),true,true);};
all('[data-color]').forEach(button=>button.onclick=()=>syncColor(button.dataset.color,true));
$('color-wheel').onpointerdown=e=>{
    if(e.button!==0||colorPointer!==null||!hasControl())return;e.preventDefault();colorPointer=e.pointerId;
    try{$('color-wheel').setPointerCapture(e.pointerId);}catch{colorPointer=null;return;}
    wheelColor(e);
};
$('color-wheel').onpointermove=e=>{if(e.pointerId===colorPointer){e.preventDefault();wheelColor(e);}};
for(const event of ['pointerup','pointercancel','lostpointercapture'])$('color-wheel').addEventListener(event,e=>{if(colorPointer===e.pointerId)resetColorPointer();});
$('color-wheel').addEventListener('keydown',e=>{
    if(!hasControl()||!['ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(e.key))return;e.preventDefault();e.stopPropagation();
    if(e.key==='ArrowLeft'||e.key==='ArrowRight')colorHue=(colorHue+(e.key==='ArrowLeft'?-5:5)+360)%360;
    else colorSaturation=Math.max(0,Math.min(1,colorSaturation+(e.key==='ArrowUp'?.05:-.05)));
    if(!colorValue)colorValue=1;
    syncColor(hsvHex(colorHue,colorSaturation,colorValue),true,true);
});
syncColor($('rgb-color').value||'#0f62fe');
$('auto-speed').oninput=()=>{$('auto-speed-value').textContent=`${$('auto-speed').value} / 160`;};
$('light-threshold').oninput=()=>{$('light-threshold-value').textContent=$('light-threshold').value;};
$('auto-speed').onchange=$('light-threshold').onchange=()=>{if(running?.mode)startAuto(running.mode,true);};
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
$('joystick').onpointerdown=e=>{
    if(e.button!==0||joystickPointer!==null||!hasControl()||!fleet?.robots.find(r=>r.id===owned)?.differential)return;
    e.preventDefault();joystickPointer=e.pointerId;
    try{$('joystick').setPointerCapture(e.pointerId);}
    catch{stopMotion();notice(t('No se pudo activar el mando. Vuelve a tocarlo.'));return;}
    ++motionVersion;running=null;motionSuppressed=false;$('joystick').classList.add('dragging');lastJoystickSend=0;moveJoystick(e);
};
$('joystick').onpointermove=e=>{if(e.pointerId===joystickPointer){e.preventDefault();moveJoystick(e);}};
for(const name of ['pointerup','pointercancel','lostpointercapture'])$('joystick').addEventListener(name,e=>{if(e.pointerId===joystickPointer)stopMotion();});
$('joystick').oncontextmenu=e=>e.preventDefault();
$('remote-stop').onclick=()=>stopMotion();
$('remote-lock').onclick=()=>{const id=owned;stopMotion();if(id)send('LOCK',{robot_id:id});};
$('remote-activate').onclick=()=>{if(!user){openLogin('operator');return;}const r=fleet?.robots.find(r=>r.id===selectedRobot);if(!r)return;stopMotion();send(r.owner===user?'UNLOCK':'CLAIM',{robot_id:r.id});};
window.addEventListener('resize',()=>{if(held||joystickPointer!==null)stopMotion();if(fleet&&role!=='ADMIN'&&currentView==='gallery')renderGallery(fleet);});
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
function startMove(button){if(!hasControl())return;++motionVersion;running=null;motionSuppressed=false;held={direction:button.dataset.direction,button};button.classList.add('held');send('MOVE',{robot_id:owned,direction:held.direction,speed:Number($('speed').value)});}
all('[data-direction]').forEach(button=>{button.onpointerdown=e=>{if(e.button!==0||held)return;e.preventDefault();try{button.setPointerCapture(e.pointerId);}catch{stopMotion();return;}startMove(button);};for(const name of ['pointerup','pointercancel','lostpointercapture'])button.addEventListener(name,()=>{if(held?.button===button)stopMotion();});button.oncontextmenu=e=>e.preventDefault();});
$('stop').onclick=()=>stopMotion();$('release').onclick=()=>{if(role==='ADMIN'){const id=owned;stopMotion();if(id)send('RELEASE',{robot_id:id});}else leaveControl();};
all('[data-routine]').forEach(button=>button.onclick=()=>startRoutine(Number(button.dataset.routine)));
$('stop-all').onclick=()=>{stopMotion(false);send('STOP_ALL');};
$('open-demo').onclick=()=>{if(role==='ADMIN')$('demo-panel').scrollIntoView({behavior:'smooth',block:'start'});};
$('demo-start').onclick=startDemo;
$('demo-test-robot').onchange=()=>selectDemoTestRobot($('demo-test-robot').value);
$('demo-test-motion').onchange=()=>renderDemoTest(fleet);
for(const key of [...demoMotionFields,'reverse_cm','forward_cm'])$('demo-test-'+key).oninput=()=>editDemoTestDraft(key,$('demo-test-'+key).value);
all('[data-demo-test-adjust]').forEach(button=>button.onclick=()=>adjustDemoTestTiming(button.dataset.demoTestAdjust,Number(button.dataset.delta)));
all('[data-demo-test-step]').forEach(button=>button.onclick=()=>startDemoTest(button.dataset.demoTestStep));
$('demo-test-validated').onchange=()=>{if(role!=='ADMIN'||demoTestLocked())return;const context=selectedDemoTestContext();if(!context)return;context.draft.validated=!!$('demo-test-validated').checked;context.draft.dirty=true;persistDemoTestDrafts();renderDemoTest(fleet);};
$('demo-test-load').onclick=reloadDemoTestProfile;
$('demo-test-save').onclick=saveDemoTestProfile;
$('demo-test-export').onclick=()=>exportDemoTestProfiles(false);
$('demo-test-export-all').onclick=()=>exportDemoTestProfiles(true);
$('demo-test-stop').onclick=()=>{if(role==='ADMIN')send('DEMO_STOP');};

$('demo-load-preset').onclick=loadDemoPreset;
$('demo-stop').onclick=()=>{if(role==='ADMIN')send('DEMO_STOP');};
$('demo-motion').onchange=()=>renderDemo(fleet);
try{if(localStorage.getItem('bfcs.demo.motion.source')==='measured')$('demo-calibration-source').value='measured';}catch{}
$('demo-calibration-source').onchange=()=>{demoError='';try{localStorage.setItem('bfcs.demo.motion.source',$('demo-calibration-source').value);}catch{}renderDemo(fleet);};
$('demo-clear-profiles').onclick=()=>{if(role!=='ADMIN'||fleet?.demo?.active)return;demoMotionProfiles={};demoImportMessage='';try{localStorage.removeItem('bfcs.demo.motion.profiles.v1');}catch{}renderDemo(fleet);};
$('demo-import').onchange=async event=>{
    if(role!=='ADMIN'||fleet?.demo?.active)return;
    try{const reports=[];for(const file of event.target.files){if(file.size>1024*1024)throw Error(t('El informe supera 1 MB.'));reports.push(JSON.parse(await file.text()));}importMotionReports(reports);}
    catch(error){demoImportMessage=error.message;notice(error.message);renderDemo(fleet);}
    finally{event.target.value='';}
};
all('[data-demo-turn]').forEach(input=>input.oninput=()=>{demoError='';renderDemo(fleet);});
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
window.addEventListener('keydown',e=>{if(e.key==='Escape'){if(role==='ADMIN'&&fleet?.demo?.active)send('DEMO_STOP');closeLogin();return;}if(!$('login').hidden||/INPUT|SELECT|TEXTAREA/.test(e.target.tagName))return;if(/^[1-6]$/.test(e.key)&&!e.repeat&&hasControl()){e.preventDefault();document.querySelector(`[data-routine="${e.key}"]`)?.click();return;}if(/^[0789]$/.test(e.key)&&!e.repeat&&hasControl()){e.preventDefault();sendEffect('SYMBOL',{'7':0,'8':1,'9':2,'0':3}[e.key]);return;}if(role!=='ADMIN'&&(currentView!=='control'||controlTab!=='drive'||e.target.closest?.('.control-tabs,.robot-functions,.robot-selector,.control-screen-heading')))return;if(e.code==='Space'){if(/BUTTON|A/.test(e.target.tagName))return;e.preventDefault();stopMotion();}if(keys[e.key]){e.preventDefault();if(!e.repeat&&!held)startMove(document.querySelector(`[data-direction="${keys[e.key]}"]`));}});
window.addEventListener('keyup',e=>{if(keys[e.key]&&held?.direction===keys[e.key])stopMotion();});
for(const event of ['pointerup','pointercancel'])window.addEventListener(event,e=>{if(e.pointerId===joystickPointer)stopMotion();});
window.addEventListener('blur',()=>stopMotion());
document.addEventListener('visibilitychange',()=>{if(document.hidden){stopMotion();if(ws)ws.close();}else{if(!connectionReplaced)connect().catch(()=>scheduleReconnect());refreshPublic();}});
window.addEventListener('pagehide',()=>{stopMotion();if(ws)ws.close();});window.addEventListener('offline',()=>{stopMotion();if(ws)ws.close();});
setInterval(()=>{if(!controlSocketReady||!ws||ws.readyState!==WebSocket.OPEN)return;if(performance.now()-lastPong>1100){stopMotion();ws.close();return;}send('PING');if(!hasControl()){controlState();return;}if(held?.command==='DRIVE')send('DRIVE',{robot_id:owned,left:held.left,right:held.right});else if(held)send('MOVE',{robot_id:owned,direction:held.direction,speed:Number($('speed').value)});else if(running?.allowLease)send('LEASE',{robot_id:owned});},100);
setInterval(()=>refreshPublic(),1000);
syncRoute();refreshLanguage();refreshPublic();ensureSession().then(me=>{if(me.role==='ADMIN')return showDashboard(me);}).catch(error=>notice(error.message));
