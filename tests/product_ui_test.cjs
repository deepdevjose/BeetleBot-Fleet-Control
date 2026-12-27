const assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');

async function main(){
    const nodes=new Map(),timeouts=new Set(),intervals=new Set(),sockets=[],sent=[];
    let serverMs=1000,revision=1,dropClaim=false,busyEffect=false,throwSend=false;
    const robots=[1,2,3,4].map(i=>({id:`BB-00${i}`,owner:'',online:true,controllable:true,locked:false,
        stop_pending:false,routines:63,differential:true,modes:9,effects:65535,mode:'MANUAL',routine:0,ack_sequence:1,sensors:{ready:true}}));
    function node(id){
        if(!nodes.has(id))nodes.set(id,{value:({'rgb-color':'#0f62fe','auto-speed':'100','light-threshold':'3000'})[id]||'',
            textContent:'',innerHTML:'',hidden:true,disabled:false,dataset:{},options:[],attributes:{},handlers:{},
            style:{setProperty(){}},classList:{remove(){},add(){},toggle(){}},
            setAttribute(k,v){this.attributes[k]=v;},addEventListener(k,v){this.handlers[k]=v;},focus(){},
            setPointerCapture(){},hasPointerCapture(){return true;},releasePointerCapture(){},
            getBoundingClientRect(){return {left:0,top:0,width:206,height:206};}});
        return nodes.get(id);
    }
    // Exercise the actual semantic step/adjust controls, with handlers wired by
    // app.js, rather than a second implementation of the frontend workflow.
    const markup=fs.readFileSync('web/index.html','utf8'),stepNodes=[],adjustNodes=[],preferences=new Map();
    for(const match of markup.matchAll(/<button\b[^>]*data-demo-test-step="([A-Z_0-9]+)"[^>]*>/g)){
        const button=node('test-step-'+match[1]);button.dataset.demoTestStep=match[1];stepNodes.push(button);
    }
    for(const match of markup.matchAll(/<button\b[^>]*data-demo-test-adjust="([a-z_0-9]+)"[^>]*data-delta="(-?\d+)"[^>]*>/g)){
        const button=node('test-adjust-'+match[1]+'-'+match[2]);button.dataset.demoTestAdjust=match[1];button.dataset.delta=match[2];adjustNodes.push(button);
    }
    const selectAll=selector=>selector==='[data-demo-test-step]'?stepNodes:selector==='[data-demo-test-adjust]'?adjustNodes:[];
    const snapshot=()=>structuredClone({type:'FLEET',server_ms:++serverMs,ownership_revision:revision,robots});
    class Socket{
        static OPEN=1;
        constructor(){this.readyState=0;this.bufferedAmount=0;sockets.push(this);queueMicrotask(()=>{this.readyState=1;this.onopen();});}
        emit(data){this.onmessage({data:JSON.stringify(data)});}
        send(raw){
            if(throwSend)throw Error('socket send failed');
            const d=JSON.parse(raw);sent.push(d);
            queueMicrotask(()=>{
                if(d.action==='AUTH'){this.emit({type:'AUTH_OK',server_ms:++serverMs});this.emit(snapshot());return;}
                if(d.action==='PING'){this.emit({type:'PONG',request:d.sequence,server_ms:++serverMs});return;}
                const r=robots.find(r=>r.id===d.robot_id);if(!r)return;
                let result='OK';
                if(d.action==='CLAIM'){
                    if(dropClaim)return;
                    r.owner='device-test';++revision;
                }else if(d.action==='RELEASE'){r.owner='';r.mode='MANUAL';r.routine=0;++revision;}
                else if(d.action==='MODE'){r.mode=d.mode;r.routine=0;result='ROUTED';}
                else if(d.action==='ROUTINE'){r.mode='MANUAL';r.routine=d.routine;result='ROUTED';}
                else if(d.action==='STOP'){r.mode='MANUAL';r.routine=0;result='STOP_REQUESTED';}
                else if(d.action==='EFFECT'){result=busyEffect?'ROUTING_FAILED':'ROUTED';busyEffect=false;}
                if(!['LEASE','DRIVE','MOVE'].includes(d.action))this.emit({type:'RESULT',request:d.sequence,result,server_ms:++serverMs});
                this.emit(snapshot());
            });
        }
        close(){if(this.readyState===3)return;this.readyState=3;robots[0].owner='';robots[0].mode='MANUAL';++revision;queueMicrotask(()=>this.onclose({code:1000}));}
    }
    const context={document:{hidden:false,body:{setAttribute(){}},documentElement:{setAttribute(){}},getElementById:node,
        querySelector:()=>null,querySelectorAll:selectAll,addEventListener(){}},localStorage:{getItem:key=>preferences.get(key)||null,setItem:(key,value)=>preferences.set(key,value),removeItem:key=>preferences.delete(key)},window:{addEventListener(){},scrollTo(){}},
        location:{protocol:'http:',host:'localhost',hash:'',pathname:'/',search:''},history:{replaceState(){}},
        innerWidth:390,performance,AbortController,TypeError,Error,Map,WebSocket:Socket,
        setTimeout(fn,ms){const t=setTimeout(()=>{timeouts.delete(t);fn();},ms);timeouts.add(t);return t;},
        clearTimeout(t){clearTimeout(t);timeouts.delete(t);},
        setInterval(fn,ms){const t=setInterval(fn,ms);intervals.add(t);return t;},
        fetch:async path=>({ok:true,json:async()=>path==='/api/fleet'?snapshot():path==='/api/session'?
            {authenticated:true,user:'device-test',role:'OPERATOR',server_ms:++serverMs}:{ws_ticket:'test-ticket',server_ms:++serverMs}})};
    let hash='';Object.defineProperty(context.location,'hash',{get:()=>hash,set:value=>{hash=value&&!value.startsWith('#')?'#'+value:value;}});
    vm.createContext(context);const run=source=>vm.runInContext(source,context),flush=()=>new Promise(setImmediate);
    try{
        run(fs.readFileSync('web/i18n.js','utf8'));run(fs.readFileSync('web/app.js','utf8'));await flush();
        await run('driveSelectedRobot()');assert.equal(run('hasControl()'),true);
        await run('startAuto("LINE")');assert.equal(run('running.mode'),'LINE');assert.equal(run('running.pending'),false);
        assert.equal(run('running.allowLease'),true,'A confirmed routed mode can renew its motor permission');
        await run('startAuto("LINE")');await flush();assert.equal(run('running'),null);assert.equal(robots[0].mode,'MANUAL');
        const first=run('startAuto("LIGHT")');assert.equal(run('running.allowLease'),false,'Pending mode sends must not keep an older motion alive');const cancel=run('startAuto("LIGHT")');await Promise.all([first,cancel]);await flush();
        assert.equal(run('running'),null,'A second tap must cancel an activation still awaiting its response');
        assert.equal(robots[0].mode,'MANUAL');
        await run('startRoutine(3)');assert.equal(run('running.id'),3);await run('startRoutine(3)');await flush();assert.equal(robots[0].routine,0);
        run("syncColor('#ff0000');colorValue=0;syncColor(hsvHex(colorHue,colorSaturation,colorValue),false,true);colorValue=1;syncColor(hsvHex(colorHue,colorSaturation,colorValue),false,true)");assert.equal(node('rgb-color').value,'#ff0000','Black intensity must not discard the selected hue');
        const before=sent.length;await run('startAuto("AVOID")');await run('startAuto("FOLLOW")');assert.equal(sent.length,before);
        const socket=sockets.at(-1);socket.emit(null);socket.emit({type:'FLEET',server_ms:1,robots:[null]});
        assert.equal(run('fleet.robots.length'),4,'Malformed messages must not replace or crash current state');
        robots[0].effects=16383;socket.emit(snapshot());
        assert.equal(node('feature-update').hidden,false,'Older firmware must explain unavailable new effects');
        const unsupported=sent.length;run('sendEffect("ANIMATION",0x01ff0000)');assert.equal(sent.length,unsupported);
        robots[0].effects=65535;socket.emit(snapshot());assert.equal(node('feature-update').hidden,true);
        busyEffect=true;
        for(let i=0;i<100;++i)run(`sendEffect('COLOR',${i})`);
        await new Promise(resolve=>setTimeout(resolve,300));
        const colors=sent.filter(d=>d.action==='EFFECT'&&d.effect==='COLOR');
        assert.ok(colors.length<=3,'Color gestures must coalesce rather than flood the router');assert.equal(colors.at(-1).value,99);
        assert.equal(run('hasControl()'),true,'An auxiliary routing retry must not cancel motor control');
        assert.equal(run('hsvHex(0,1,1)'),'#ff0000');assert.equal(run('hsvHex(120,1,1)'),'#00ff00');assert.equal(run('hsvHex(240,1,1)'),'#0000ff');
        node('joystick').setPointerCapture=()=>{throw Error('lost active pointer');};
        const event={button:0,pointerId:7,clientX:103,clientY:0,preventDefault(){}};
        node('joystick').onpointerdown(event);await flush();assert.equal(run('joystickPointer'),null);assert.equal(run('held'),null);
        node('joystick').setPointerCapture=()=>{};node('joystick').onpointerdown(event);await flush();assert.equal(run('joystickPointer'),7);
        run('stopMotion()');await flush();assert.equal(run('joystickPointer'),null);
        throwSend=true;assert.equal(run('send("DRIVE",{robot_id:owned,left:80,right:80})'),false);await flush();
        assert.equal(run('controlSocketReady'),false);assert.equal(run('held'),null);assert.equal(run('running'),null);
        throwSend=false;await run('connect()');await run('driveSelectedRobot()');assert.equal(run('hasControl()'),true);
        sockets.at(-1).bufferedAmount=10000;assert.equal(run('send("DRIVE",{robot_id:owned,left:80,right:80})'),false);await flush();
        assert.equal(run('held'),null);assert.equal(run('controlSocketReady'),false);
        await run('connect()');await run('driveSelectedRobot()');await run('leaveControl()');
        dropClaim=true;await run('driveSelectedRobot()');assert.equal(run('claimPending'),false,'A lost claim result must release the Drive spinner');
        dropClaim=false;await run('driveSelectedRobot()');assert.equal(run('currentView'),'control','Drive recovers after a request timeout without a reload');
        await run('leaveControl()');run('closeControlSocket()');await flush();serverMs=1;revision=0;await run('refreshPublic()');
        assert.ok(run('lastSnapshotMs')<1000,'The public gallery must accept a restarted gateway clock');
        // The admin demo cannot launch with missing robots, firmware, ownership
        // conflicts or unmeasured angles; the visual mode never requests motion.
        run("role='ADMIN';user='admin';controlSocketReady=true;demoMacSignature='';fleet.demo={active:false,phase:'Lista'};fleet.robots.forEach((r,i)=>Object.assign(r,{online:true,controllable:true,demo_ready:true,demo_version:2,differential:true,effects:65535,movement:'STOP',owner:'',locked:false,mac:'02:00:00:00:00:0'+(i+1)}));renderDemo(fleet)");
        assert.equal(node('demo-start').disabled,false);
        run("fleet.robots[2].demo_ready=false;renderDemo(fleet)");assert.equal(node('demo-start').disabled,true);
        run("fleet.robots[2].demo_ready=true;fleet.robots[1].owner='device-2';renderDemo(fleet)");assert.equal(node('demo-start').disabled,true);
        run("fleet.robots[1].owner='';$('demo-motion').checked=true;renderDemo(fleet)");assert.equal(node('demo-start').disabled,true);
        for(let i=1;i<=4;++i)for(const side of ['left','right'])node(`demo-turn-${i}-${side}`).value='600';
        run('renderDemo(fleet)');assert.equal(node('demo-start').disabled,false);
        run("fleet.robots[0].demo_version=1;renderDemo(fleet)");assert.equal(node('demo-start').disabled,true,'Moving demos require the robot neutral-drive safety fix');
        run("$('demo-motion').checked=false;renderDemo(fleet)");assert.equal(node('demo-start').disabled,false,'The visual mode remains available on the previous demo firmware');
        run("fleet.robots[0].demo_version=2;$('demo-motion').checked=true;renderDemo(fleet)");
        run("fleet.robots[3].mac='02:00:00:00:00:ff';renderDemo(fleet)");assert.equal(node('demo-start').disabled,true,'A replacement robot must not inherit another unit turn times');
        run("$('demo-motion').checked=false;renderDemo(fleet);request=async(action,body)=>{window.demoRequest={action,body};return {result:'OK'};}");
        await run('startDemo()');assert.equal(context.window.demoRequest.action,'DEMO_START');assert.equal(context.window.demoRequest.body.motion,false);
        run("fleet.demo.active=true;renderDemo(fleet)");assert.equal(node('demo-start').disabled,true);assert.equal(node('demo-stop').disabled,false);
        run("role='OPERATOR';renderDemo(fleet)");assert.equal(node('demo-start').disabled,true);assert.equal(node('demo-stop').disabled,true);
        run("role='ADMIN';fleet.demo.active=false;controlSocketReady=true;$('demo-motion').checked=true;demoMotionProfiles={};demoImportMessage='';renderDemo(fleet)");
        const reports=JSON.parse(run("JSON.stringify(fleet.robots.map((r,i)=>({format:'BFCS-motion-calibration-v1',robots:[{id:r.id,mac:r.mac,speed_turn:90,speed_linear:80,turn_left_90_ms:900+i,turn_right_90_ms:1100+i,turn_left_45_ms:480+i,turn_right_45_ms:570+i,reverse_ms:500+i,reverse_cm:25,forward_ms:800+i,forward_cm:40,samples:[]}]})))"));
        run(`importMotionReports(${JSON.stringify([reports[0]])})`);
        assert.equal(node('demo-calibration-source').value,'measured');assert.equal(node('demo-start').disabled,true);
        for(let i=1;i<4;++i)run(`importMotionReports(${JSON.stringify([reports[i]])})`);
        assert.equal(node('demo-start').disabled,false,'Reports for four physical MACs can be combined');
        const beforeImport=run('JSON.stringify(demoMotionProfiles)');
        const wrong=structuredClone(reports[0]);wrong.robots[0].mac='02:00:00:00:00:99';
        assert.throws(()=>run(`importMotionReports(${JSON.stringify([wrong])})`));
        assert.equal(run('JSON.stringify(demoMotionProfiles)'),beforeImport,'A mismatched report must not partially overwrite saved profiles');
        const badSpeed=structuredClone(reports[0]);badSpeed.robots[0].speed_turn=80;
        assert.throws(()=>run(`importMotionReports(${JSON.stringify([badSpeed])})`));
        assert.throws(()=>run("importMotionReports([{format:'other',robots:[]}])"));
        await run('startDemo()');
        assert.equal(context.window.demoRequest.body.motion,true);assert.equal(context.window.demoRequest.body.motion_ms.length,24);
        assert.equal(context.window.demoRequest.body.motion_ms[2],480,'45° must use its own measurement, not half the 90° time');
        assert.equal(context.window.demoRequest.body.robot_macs.length,4);
        const wire={version:1,sequence:4294967295,at_ms:4294967295,action:'DEMO_START',motion:true,motion_ms:Array(24).fill(6000),robot_macs:Array(4).fill('aa:bb:cc:dd:ee:ff')};
        assert.ok(Buffer.byteLength(JSON.stringify(wire))<384,'The complete measured request must fit the gateway inbound frame');
        run("fleet.robots[0].mac='02:00:00:00:00:fe';renderDemo(fleet)");assert.equal(node('demo-start').disabled,true);
        run(`fleet.robots[0].mac=${JSON.stringify(reports[0].robots[0].mac)};demoMotionProfiles={}`);
        const partial=structuredClone(reports[0]);partial.robots[0].turn_left_45_ms=null;
        run(`importMotionReports(${JSON.stringify([partial])})`);assert.equal(node('demo-start').disabled,true);
        assert.equal(run(`demoMotionProfiles[${JSON.stringify(partial.robots[0].mac.toUpperCase())}].turn_left_45_ms`),null,'Missing measured angles stay unknown');
        const completion=structuredClone(reports[0]);for(const key of ['turn_left_90_ms','turn_right_90_ms','turn_right_45_ms','reverse_ms','reverse_cm','forward_ms','forward_cm'])completion.robots[0][key]=null;
        run(`importMotionReports(${JSON.stringify([completion,...reports.slice(1)])})`);assert.equal(node('demo-start').disabled,false,'Partial reports can complete previously recorded values');
        run("$('demo-clear-profiles').onclick()");assert.equal(run('Object.keys(demoMotionProfiles).length'),0);assert.equal(node('demo-start').disabled,true);
        // A built-in trial report is opt-in. Its provisional origin survives
        // normalization/storage, and a complete independently measured profile
        // must never be replaced by clicking the convenience button.
        run("$('demo-motion').checked=false;renderDemo(fleet)");assert.equal(node('demo-load-preset').hidden,true,'Raw development sources have no built-in preset');
        run("$('demo-load-preset').onclick()");assert.equal(run('Object.keys(demoMotionProfiles).length'),0);
        const preset={format:'BFCS-motion-calibration-v1',robots:reports.map((report,i)=>({...report.robots[0],provisional:i>0,source:i?'copied_for_trial':'user_reported',...(i?{source_robot:'BB-001',copied_from:'BB-001',source_mac:reports[0].robots[0].mac}:{})}))};
        context.window.BFCS_MOTION_PRESET=preset;
        run('renderDemo(fleet)');assert.equal(node('demo-load-preset').hidden,false);assert.equal(run('Object.keys(demoMotionProfiles).length'),0,'Availability must not load or enable movement on startup');
        const independent=structuredClone(reports[1]);independent.robots[0].turn_left_90_ms=1450;
        run(`importMotionReports(${JSON.stringify([independent])})`);
        const requestBeforePreset=context.window.demoRequest;
        run("$('demo-load-preset').onclick()");
        assert.equal(run(`demoMotionProfiles[${JSON.stringify(reports[1].robots[0].mac.toUpperCase())}].turn_left_90_ms`),1450,'A complete measured profile must survive loading the trial preset');
        assert.equal(run(`demoMotionProfiles[${JSON.stringify(reports[1].robots[0].mac.toUpperCase())}].provisional`),false);
        assert.equal(run(`demoMotionProfiles[${JSON.stringify(reports[2].robots[0].mac.toUpperCase())}].copied_from`),'BB-001');
        assert.equal(run(`normalizeMotionProfile(demoMotionProfiles[${JSON.stringify(reports[2].robots[0].mac.toUpperCase())}]).provisional`),true);
        assert.match(node('demo-measurements').innerHTML,/Prueba: copiado de BB-001/);
        assert.match(node('demo-import-status').textContent,/conservados: 1/);
        assert.equal(node('demo-motion').checked,false,'Loading the preset does not enable motion');
        assert.equal(context.window.demoRequest,requestBeforePreset,'Loading the preset sends no command or starts a demo');
        run("role='OPERATOR';renderDemo(fleet)");assert.equal(node('demo-load-preset').disabled,true);
        // Demo test executes the same choreography on one exact physical unit.
        run("role='ADMIN';controlSocketReady=true;fleet.demo={active:false,test_supported:true,result:'OK'};fleet.robots.forEach((r,i)=>{r.online=i===0;r.owner='';r.mode='MANUAL';r.routine=0;r.movement='STOP';r.demo_ready=true;r.demo_version=2;r.controllable=true;r.locked=false;r.midi_playing=false});demoTestDrafts={};demoTestSelected='BB-001';demoTestMountedKey='';demoTestPending=false;demoTestAwaiting=null;renderDemo(fleet)");
        assert.equal(stepNodes.length,13);assert.equal(adjustNodes.length,24);
        assert.equal(node('test-step-LEFT_90').disabled,false,'Only the selected unit must be online');
        const beforeTestEdit=context.window.demoRequest;
        run("$('demo-test-motion').checked=true;$('demo-test-motion').onchange();$('demo-test-turn_left_90_ms').value='913';$('demo-test-turn_left_90_ms').oninput()");
        assert.equal(run('selectedDemoTestContext().draft.values.turn_left_90_ms'),'913');
        assert.equal(run('measuredProfiles(fleet.robots)[0].turn_left_90_ms'),900,'Editing a draft does not overwrite the fleet profile');
        run("selectDemoTestRobot('BB-002');selectDemoTestRobot('BB-001');renderDemo(fleet)");
        assert.equal(node('demo-test-turn_left_90_ms').value,'913','Switching robots or receiving telemetry preserves the unsaved draft');
        assert.equal(context.window.demoRequest,beforeTestEdit,'Selecting or editing a robot cannot start a test');
        node('test-adjust-turn_left_90_ms-1').onclick();
        assert.equal(node('demo-test-turn_left_90_ms').value,'914','Fine adjustment uses a 1 ms input increment');
        assert.ok(preferences.has('bfcs.demo.test.drafts.v1'));
        run("$('demo-test-reverse_cm').value='';$('demo-test-reverse_cm').oninput();$('demo-test-forward_cm').value='';$('demo-test-forward_cm').oninput();$('demo-test-save').onclick()");
        assert.equal(run('measuredProfiles(fleet.robots)[0].turn_left_90_ms'),914);
        assert.equal(run('measuredProfiles(fleet.robots)[0].reverse_cm'),null,'Distances remain optional annotations');
        assert.equal(run('measuredProfiles(fleet.robots)[0].provisional'),true,'Saving an unvalidated draft remains a trial profile');
        assert.equal(run('completeMotionProfile(measuredProfiles(fleet.robots)[0])'),true,'Six complete timings work without a distance claim');
        assert.match(node('demo-measurements').innerHTML,/500 ms/);
        assert.equal(context.window.demoRequest,beforeTestEdit,'Saving a profile never sends a command');
        assert.equal(node('demo-motion').checked,false,'Saving does not enable fleet movement');
        assert.equal(run('demoTestReport().robots.length'),1);assert.equal(run('demoTestReport(true).robots.length'),4);
        run("$('demo-test-validated').checked=true;$('demo-test-validated').onchange();$('demo-test-save').onclick()");
        assert.equal(run('measuredProfiles(fleet.robots)[0].source'),'admin_demo_test');
        assert.equal(run('measuredProfiles(fleet.robots)[0].provisional'),false,'Measured provenance requires explicit unit-specific validation');
        run("$('demo-test-turn_left_90_ms').value='915';$('demo-test-turn_left_90_ms').oninput()");
        assert.equal(node('demo-test-validated').checked,false,'Any adjustment clears prior validation');
        run("$('demo-test-load').onclick()");assert.equal(node('demo-test-turn_left_90_ms').value,'914','Reloading explicitly discards the draft in favor of the saved profile');
        run("selectDemoTestRobot('BB-003');$('demo-test-validated').checked=true;$('demo-test-validated').onchange();$('demo-test-validated').checked=false;$('demo-test-validated').onchange();$('demo-test-save').onclick()");
        assert.equal(run('measuredProfiles(fleet.robots)[2].copied_from'),'BB-001','Unvalidated editing preserves the copied trial origin');
        assert.equal(run('measuredProfiles(fleet.robots)[2].provisional'),true);
        run("selectDemoTestRobot('BB-001');request=async(action,body)=>{window.demoRequest={action,body};return {result:'OK',server_ms:500000};}");
        for(const step of ['REVERSE','PARTNERS','PARTNER_HELLO','FRONT','AUDIENCE_HELLO','SOLO','HOME','SEQUENCE','LEFT_45','RIGHT_45','LEFT_90','RIGHT_90']){
            run('demoTestAwaiting=null;renderDemo(fleet)');await node('test-step-'+step).onclick();
            assert.equal(context.window.demoRequest.action,'DEMO_TEST_START');assert.equal(context.window.demoRequest.body.step,step);
            assert.equal(context.window.demoRequest.body.robot_id,'BB-001');assert.equal(context.window.demoRequest.body.robot_mac,reports[0].robots[0].mac.toUpperCase());
            assert.equal(context.window.demoRequest.body.motion,true);
            assert.deepEqual(Array.from(context.window.demoRequest.body.motion_ms),[914,1100,480,570,500,800],'Exact timing order uses each independent angle and travel duration');
        }
        const lockedValue=node('demo-test-turn_left_90_ms').value;
        run("adjustDemoTestTiming('turn_left_90_ms',1);selectDemoTestRobot('BB-002')");
        assert.equal(node('demo-test-turn_left_90_ms').value,lockedValue);assert.equal(run('demoTestSelected'),'BB-001','Waiting for the start snapshot locks selection and edits');
        run("fleet.demo={active:true,test:true,robot_id:'BB-001',step:'SOLO',phase:'Solo',progress:37,test_supported:true};renderDemo(fleet)");
        assert.equal(node('demo-test-robot').disabled,true);assert.equal(node('demo-test-save').disabled,true);assert.equal(node('demo-test-stop').disabled,false);assert.equal(node('demo-test-progress').value,37);
        assert.equal((node('demo-robots').innerHTML.match(/En Demo test/g)||[]).length,1,'Only the chosen robot is described as participating');
        const requestDuringActive=context.window.demoRequest;await run("startDemoTest('REVERSE')");assert.equal(context.window.demoRequest,requestDuringActive);
        run("fleet.demo={active:false,test_supported:true,result:'DEMO_STOPPED'};renderDemo(fleet);editDemoTestDraft('turn_left_90_ms','');request=async(action,body)=>{window.demoRequest={action,body};return {result:'OK'};}");
        assert.equal(node('test-step-LEFT_90').disabled,true);assert.equal(node('test-step-ANIMATIONS').disabled,false);
        await node('test-step-ANIMATIONS').onclick();assert.equal(context.window.demoRequest.body.motion,false);assert.equal('motion_ms' in context.window.demoRequest.body,false,'Animation tests always keep motors off, even with the motion checkbox enabled');
        run("demoTestAwaiting=null;$('demo-test-motion').checked=false;renderDemo(fleet)");await node('test-step-PARTNERS').onclick();assert.equal(context.window.demoRequest.body.motion,false,'Every phase also supports a motor-free preview');
        run("demoTestAwaiting=null;$('demo-test-load').onclick();$('demo-test-motion').checked=true;renderDemo(fleet)");
        const beforeInvalid=context.window.demoRequest;
        for(const invalid of ['', '99','6001','100.5']){run(`editDemoTestDraft('turn_left_90_ms',${JSON.stringify(invalid)})`);await run("startDemoTest('LEFT_90')");assert.equal(context.window.demoRequest,beforeInvalid);}
        run("editDemoTestDraft('turn_left_90_ms','6000');renderDemo(fleet)");assert.equal(node('test-step-LEFT_90').disabled,false,'6000 ms is valid and never truncated');
        for(const edit of ["fleet.robots[0].online=false","fleet.robots[0].demo_version=1","fleet.robots[0].owner='another-device'","fleet.demo.test_supported=false","fleet.robots[1].online=true;fleet.robots[1].movement='LEFT'"]){
            run(edit+';renderDemo(fleet)');await run("startDemoTest('LEFT_90')");assert.equal(context.window.demoRequest,beforeInvalid);
            run("fleet.robots[0].online=true;fleet.robots[0].demo_version=2;fleet.robots[0].owner='';fleet.demo.test_supported=true;fleet.robots[1].online=false;fleet.robots[1].movement='STOP'");
        }
        run("fleet.robots[0].mac='02:00:00:00:00:99'");assert.equal(run('demoTestReport().robots.length'),0,'A stale selection exports no mismatched or null profile');await run("startDemoTest('LEFT_90')");assert.equal(context.window.demoRequest,beforeInvalid,'A replacement MAC cannot execute stale mounted timings');
        assert.equal(node('demo-test-turn_left_90_ms').value,'','The replacement plate begins with unknown timings');
        run(`fleet.robots[0].mac=${JSON.stringify(reports[0].robots[0].mac)};renderDemo(fleet)`);assert.equal(node('demo-test-turn_left_90_ms').value,'6000','Returning to the original physical unit restores its own draft');
        run("role='OPERATOR';renderDemo(fleet)");await run("startDemoTest('ANIMATIONS')");assert.equal(context.window.demoRequest,beforeInvalid);assert.equal(node('demo-test-save').disabled,true);assert.equal(node('test-step-ANIMATIONS').disabled,true);
        assert.equal(/\son(?:click|change|input)=/i.test(markup),false,'New controls keep handlers in the CSP-compatible external script');
        assert.ok(markup.includes('ciclos de unos 20 ms'));assert.ok(markup.includes('sin volver automáticamente'));
        console.log('Demo test UI: single-unit readiness, all real phases, exact MAC/timing payloads, motor-free previews, draft isolation, explicit validated saving, optional cm, bounds, stale identity and active locks passed');
        console.log('Built-in Demo preset: explicit admin load only, no startup motion, provisional origin preserved and independent measurements retained passed');
        console.log('Measured Demo import: exact MAC binding, partial merge, absent-angle guard, distinct 45° times, fixed speeds and bounded payload passed');
        console.log('Demo UI: admin-only controls, four-robot readiness, calibration, replacement MAC isolation and visual-only request passed');
        console.log('Product UI: toggles/pending cancellation, bounded color queue, busy retry, malformed frames, pointer failure, socket/backpressure, Drive timeout/retry and gateway restart passed');
    }finally{run('closeControlSocket()');for(const t of timeouts)clearTimeout(t);for(const t of intervals)clearInterval(t);}
}
main().catch(error=>{console.error(error);process.exitCode=1;});
