async page => {
    const errors=[],frames=[];
    page.on('pageerror',e=>errors.push(e.message));
    page.on('console',m=>{if(m.type()==='error')errors.push(m.text());});
    page.on('websocket',socket=>socket.on('framesent',event=>{
        try{const d=JSON.parse(event.payload);if(['MODE','STOP','ROUTINE','EFFECT','DRIVE','LEASE'].includes(d.action))frames.push(d);}catch{}
    }));
    const check=(value,message)=>{if(!value)throw Error(message);};
    const waitControl=()=>page.waitForFunction(()=>hasControl());
    const waitEffects=()=>page.waitForFunction(()=>!effectSending&&effectQueue.size===0);
    await page.goto('http://192.168.4.1/');
    await page.locator('#language').selectOption('es');
    await page.setViewportSize({width:390,height:844});
    await page.locator('#navigate-control').click();
    await page.waitForFunction(()=>document.body.dataset.view==='control');await waitControl();
    const before=await page.evaluate(()=>structuredClone(fleet));
    check(before.health.firmware==='gateway-1.5.0-product','Wrong gateway firmware');
    const robot=before.robots.find(r=>r.id==='BB-001');
    check(robot.firmware==='bfcs-1.4.0-product'&&robot.modes===9&&robot.effects===65535,'Wrong robot firmware/capabilities');
    check(!await page.locator('.modes-pane').isVisible(),'Automatic still appears in Controller');
    check(await page.locator('[data-mode="AVOID"],[data-mode="FOLLOW"]').count()===0,'Retired modes remain');
    const outcomes={};
    try{
        // Bench-only gesture; user was asked to keep the wheels raised.
        const joy=await page.locator('#joystick').boundingBox();
        await page.mouse.move(joy.x+joy.width/2,joy.y+joy.height/2);await page.mouse.down();
        await page.mouse.move(joy.x+joy.width/2,joy.y+joy.height/2-45);await page.waitForTimeout(250);await page.mouse.up();
        await page.waitForFunction(()=>held===null&&joystickPointer===null);await waitControl();
        outcomes.joystickRelease=true;
        await page.locator('button[data-control-tab="modes"]').click();
        for(const [selector,value] of [['#auto-speed','20'],['#light-threshold','4000']])
            await page.locator(selector).evaluate((input,value)=>{input.value=value;input.dispatchEvent(new Event('input',{bubbles:true}));input.dispatchEvent(new Event('change',{bubbles:true}));},value);
        await page.locator('[data-mode="LIGHT"]').click();
        await page.waitForFunction(()=>running?.mode==='LIGHT'&&!running.pending);
        await page.locator('[data-mode="LIGHT"]').click();
        await page.waitForFunction(()=>running===null&&fleet.robots.find(r=>r.id===owned)?.mode==='MANUAL');await waitControl();
        outcomes.modeToggle=true;
        await page.locator('[data-routine="4"]').click();await page.waitForFunction(()=>running?.id===4&&!running.pending);
        await page.locator('[data-routine="4"]').click();await page.waitForFunction(()=>running===null&&!fleet.robots.find(r=>r.id===owned)?.routine);await waitControl();
        outcomes.sceneToggle=true;
        await page.evaluate(()=>window.scrollTo(0,0));await page.screenshot({path:'output/playwright/product-live-automatic-mobile.png',fullPage:true});
        await page.locator('button[data-control-tab="effects"]').click();
        await page.locator('#color-wheel').scrollIntoViewIfNeeded();
        const rect=await page.locator('#color-wheel').boundingBox(),start=frames.length;
        await page.mouse.move(rect.x+rect.width/2,rect.y+rect.height/2);await page.mouse.down();
        for(let i=0;i<25;++i){const angle=i/25*Math.PI*2;await page.mouse.move(rect.x+rect.width/2+Math.cos(angle)*90,rect.y+rect.height/2+Math.sin(angle)*90);}
        await page.mouse.up();await waitEffects();
        outcomes.colorGestureCommands=frames.slice(start).filter(d=>d.effect==='COLOR').length;
        check(outcomes.colorGestureCommands>0&&outcomes.colorGestureCommands<20,'Color wheel flood or no send');
        for(let program=1;program<=6;++program){await waitControl();await page.locator(`[data-program="${program}"]`).click();await waitEffects();await page.waitForTimeout(120);}
        for(const sound of [2,4]){await waitControl();await page.locator(`[data-effect="SOUND"][data-value="${sound}"]`).click();await waitEffects();await page.waitForTimeout(650);}
        await page.locator('[data-color="#46d68e"]').click();await waitEffects();
        check(await page.locator('[data-color="#ff304f"]').evaluate(e=>getComputedStyle(e).backgroundColor)==='rgb(255, 48, 79)','CSP blocked swatches');
        await page.evaluate(()=>window.scrollTo(0,0));await page.screenshot({path:'output/playwright/product-live-customize-mobile.png',fullPage:true});
        const after=await page.evaluate(()=>structuredClone(fleet));
        const finalRobot=after.robots.find(r=>r.id==='BB-001');
        check(finalRobot.online&&finalRobot.controllable,'Robot became unavailable');
        check(after.health.ack_timeouts===before.health.ack_timeouts,'Important command ACK timeout');
        check(finalRobot.watchdog_stops===robot.watchdog_stops,'Unexpected motor watchdog');
        check(errors.length===0,errors.join('; '));
        outcomes.animations=6;outcomes.soundCommands=[2,4];
        await page.locator('#screen-stop').click();await waitControl();
        for(let attempt=0;attempt<3;++attempt){
            await page.locator('#back-to-robots').click();await page.waitForFunction(()=>document.body.dataset.view==='gallery');
            await page.locator('#navigate-control').click();await page.waitForFunction(()=>document.body.dataset.view==='control');await waitControl();
        }
        outcomes.driveReentries=3;
        return {source:'physical ESP32-S3 gateway and BB-001',before,after,outcomes,errors,commands:frames};
    }finally{
        if(await page.locator('#screen-stop').isEnabled())await page.locator('#screen-stop').click();
        if(await page.locator('#back-to-robots').isVisible())await page.locator('#back-to-robots').click();
    }
}
