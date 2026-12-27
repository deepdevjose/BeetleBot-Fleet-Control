const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const source=fs.readFileSync('web/app.js','utf8');
async function harness(mode){
    const nodes=new Map(),timers=new Map();let nextTimer=0,loginCalls=0,socketCalls=0,sessionCalls=0,logged=false,submitted;
    const robots=[1,2,3,4].map(i=>({id:`BB-00${i}`,owner:'',online:false,controllable:false,profile:'',routines:7}));
    function node(id){
        if(!nodes.has(id)){
            const item={value:'',textContent:'',hidden:id==='login'||id==='admin-panel',disabled:false,dataset:{},options:[],attributes:{},setAttribute(k,v){this.attributes[k]=v;},getAttribute(k){return this.attributes[k];},style:{setProperty(){}},classList:{remove(){},add(){},toggle(){}},handlers:{},addEventListener(event,handler){this.handlers[event]=handler;},focus(){}};
            let html='';Object.defineProperty(item,'innerHTML',{get:()=>html,set:value=>{html=value;item.options=[...value.matchAll(/<option value="([^"]*)"/g)].map(m=>({value:m[1]}));if(item.options.length&&!item.options.some(o=>o.value===item.value))item.value=item.options[0].value;}});
            nodes.set(id,item);
        }return nodes.get(id);
    }
    const context={document:{hidden:false,body:{setAttribute(){}},documentElement:{setAttribute(){}},getElementById:node,querySelector:()=>null,querySelectorAll:()=>[],addEventListener(){}},window:{addEventListener(){}},innerWidth:1440,history:{replaceState(){}},location:{protocol:'http:',host:'192.168.4.1',hash:'#control/BB-001',pathname:'/',search:''},performance,AbortController,TypeError,Error,Map,
        WebSocket:class{static OPEN=1;constructor(){++socketCalls;this.readyState=0;}close(){}},
        setInterval:()=>1,clearTimeout:id=>timers.delete(id),setTimeout:(callback,delay)=>{const id=++nextTimer;timers.set(id,{callback,delay});return id;},
        fetch:async(path,options)=>{
            if(path==='/api/fleet')return{ok:true,json:async()=>({type:'FLEET',server_ms:1000,robots})};
            if(path==='/api/session'){++sessionCalls;assert.deepEqual(JSON.parse(options.body),{});return {ok:mode!=='blocked',json:async()=>mode==='blocked'?{result:'DEVICE_BLOCKED'}:{authenticated:true,user:'device-1',role:'OPERATOR',server_ms:1000}};}
            if(path==='/api/me')return{ok:true,json:async()=>logged?{authenticated:true,user:submitted.username,role:submitted.username==='admin'?'ADMIN':'OPERATOR',server_ms:1000}:{authenticated:false}};
            assert.equal(path,'/api/login');++loginCalls;submitted=JSON.parse(options.body);
            if(mode==='bad-password')return{ok:false,status:401,json:async()=>({result:'INVALID_CREDENTIALS'})};
            if(mode==='broken-json')return{ok:true,json:async()=>{throw new SyntaxError('bad JSON');}};
            return new Promise((resolve,reject)=>options.signal.addEventListener('abort',()=>reject(new DOMException('aborted','AbortError'))));
        }};
    vm.createContext(context);vm.runInContext(fs.readFileSync('web/i18n.js','utf8'),context,{filename:'web/i18n.js'});vm.runInContext(source,context,{filename:'web/app.js'});await new Promise(setImmediate);
    assert.equal(node('dashboard').hidden,false);assert.equal(node('login').hidden,true);assert.equal(node('admin-panel').hidden,true);
    assert.equal(socketCalls,0,'Gallery sessions do not allocate control sockets');assert.equal(loginCalls,0);assert.equal(sessionCalls,1);
    assert.equal(node('navigate-control').disabled,true,'Offline robots cannot open controls');
    if(mode==='blocked'){assert.match(node('notice').textContent,/dispositivo.*bloqueado/);return;}
    node('open-admin').onclick();assert.equal(node('admin-password').hidden,false);
    node('password').value='admin-test';node('user').value='admin';
    const task=node('login-form').handlers.submit({preventDefault(){}});
    if(mode==='timeout'){assert.equal(node('login-submit').disabled,true);const timer=[...timers.values()].find(t=>t.delay===8000);assert.ok(timer);timer.callback();}
    await task;await new Promise(setImmediate);
    assert.equal(loginCalls,1);assert.deepEqual(submitted,{username:'admin',password:'admin-test'});
    assert.equal(node('login-submit').disabled,false);assert.equal(timers.size,0);
    assert.equal(socketCalls,0);assert.equal(node('dashboard').hidden,false);assert.equal(node('login').hidden,false);
    assert.match(node('login-error').textContent,mode==='timeout'?/no respondió a tiempo/:mode==='bad-password'?/administrador incorrecta/:/Respuesta no válida/);

}
(async()=>{for(const mode of ['timeout','bad-password','broken-json','blocked'])await harness(mode);console.log('Dashboard: automatic visitor sessions, offline route guard, device blocking, admin credentials and login timeout recovery passed');})().catch(error=>{console.error(error);process.exitCode=1;});
