async page => {
    const errors=[],frames=[];
    page.on('pageerror',e=>errors.push(e.message));
    page.on('console',m=>{if(m.type()==='error')errors.push(m.text());});
    page.on('websocket',socket=>socket.on('framesent',event=>{
        try{const d=JSON.parse(event.payload);if(['MODE','STOP','ROUTINE','EFFECT','DRIVE','LEASE'].includes(d.action))frames.push(d);}catch{}
    }));
    const check=(value,message)=>{if(!value)throw Error(message);};
    await page.goto('http://127.0.0.1:8765/');
    await page.locator('#navigate-control').click();
    await page.waitForFunction(()=>document.body.dataset.view==='control');
    let combinations=0;
    try{
        await page.setViewportSize({width:1440,height:1000});
        check(await page.locator('#joystick').isVisible(),'Controller has no joystick');
        check(!await page.locator('.modes-pane').isVisible(),'Automatic leaked into Controller');
        check(!await page.locator('.routine-list').isVisible(),'Scenes leaked into Controller');
        check(await page.locator('[data-mode="AVOID"],[data-mode="FOLLOW"]').count()===0,'Retired modes still exist');
        await page.evaluate(()=>window.scrollTo(0,0));
        await page.screenshot({path:'output/playwright/product-controller-desktop.png',fullPage:true});
        await page.locator('button[data-control-tab="modes"]').click();
        for(const mode of ['LINE','LIGHT']){
            const button=page.locator(`[data-mode="${mode}"]`);
            await button.click();
            await page.waitForFunction(mode=>running?.mode===mode&&!running.pending,mode);
            check(await button.getAttribute('aria-pressed')==='true','Mode did not show selected');
            await page.setViewportSize({width:390,height:844});
            check(await page.evaluate(mode=>running?.mode===mode,mode),'A mobile viewport resize cancelled autonomy');
            await button.click();
            await page.waitForFunction(()=>fleet.robots.find(r=>r.id===owned)?.mode==='MANUAL'&&running===null);
            check(await button.getAttribute('aria-pressed')==='false','Mode did not toggle off');
        }
        await page.locator('[data-routine="4"]').click();
        await page.waitForFunction(()=>running?.id===4&&!running.pending);
        await page.locator('[data-routine="4"]').click();
        await page.waitForFunction(()=>running===null&&!fleet.robots.find(r=>r.id===owned)?.routine);
        await page.evaluate(()=>window.scrollTo(0,0));
        await page.screenshot({path:'output/playwright/product-automatic-mobile.png',fullPage:true});
        await page.locator('button[data-control-tab="effects"]').click();
        check(await page.locator('#color-wheel').isVisible(),'Mobile wheel missing');
        check(await page.getByRole('button',{name:'Apply color',exact:true}).count()===0,'Extra apply button remains');
        const before=frames.length,rect=await page.locator('#color-wheel').boundingBox();
        await page.mouse.move(rect.x+rect.width/2,rect.y+rect.height/2);await page.mouse.down();
        for(let i=0;i<25;++i){const angle=i/25*Math.PI*2;await page.mouse.move(rect.x+rect.width/2+Math.cos(angle)*90,rect.y+rect.height/2+Math.sin(angle)*90);}
        await page.mouse.up();
        await page.waitForFunction(()=>!effectSending&&effectQueue.size===0);
        const colors=frames.slice(before).filter(d=>d.action==='EFFECT'&&d.effect==='COLOR');
        check(colors.length>0&&colors.length<20,'Color wheel did not coalesce updates');
        await page.locator('[data-color="#46d68e"]').click();
        await page.waitForFunction(()=>!effectSending&&effectQueue.size===0);
        check(frames.some(d=>d.action==='EFFECT'&&d.effect==='COLOR'&&d.value===0x46d68e),'Swatch did not apply directly');
        check(await page.locator('[data-color="#ff304f"]').evaluate(e=>getComputedStyle(e).backgroundColor)==='rgb(255, 48, 79)','CSP blocked swatch colors');
        await page.locator('[data-program="1"]').click();
        await page.waitForFunction(()=>!effectSending&&effectQueue.size===0);
        check(frames.some(d=>d.effect==='ANIMATION'&&(d.value>>>24)===1),'Animation not sent');
        await page.locator('[data-effect="SOUND"][data-value="2"]').click();
        await page.waitForFunction(()=>!effectSending&&effectQueue.size===0);
        check(frames.some(d=>d.effect==='SOUND'&&d.value===2),'Sound not sent');
        check(await page.locator('[data-effect="SOUND"]').count()===9,'Expected nine sound presets');
        await page.evaluate(()=>window.scrollTo(0,0));
        await page.screenshot({path:'output/playwright/product-customize-mobile.png',fullPage:true});
        for(const width of [1440,768,390]){
            await page.setViewportSize({width,height:width===390?844:1000});
            for(const language of ['es','en','zh-CN']){
                await page.locator('#language').selectOption(language);
                for(const theme of ['light','dark']){
                    if(await page.locator('html').getAttribute('data-theme')!==theme)await page.locator('#theme-toggle').click();
                    for(const tab of ['drive','modes','effects','sensors']){
                        await page.locator(`button[data-control-tab="${tab}"]`).click();
                        check(!await page.evaluate(()=>document.documentElement.scrollWidth>innerWidth),`Overflow ${width}/${language}/${theme}/${tab}`);
                        check(await page.locator('#joystick').isVisible()===(tab==='drive'),'Controller visibility mismatch');
                        check(await page.locator('.modes-pane').isVisible()===(tab==='modes'),'Automatic visibility mismatch');
                        ++combinations;
                    }
                }
            }
        }
        await page.locator('#language').selectOption('es');
        await page.locator('button[data-control-tab="effects"]').click();
        await page.evaluate(()=>window.scrollTo(0,0));
        await page.screenshot({path:'output/playwright/product-customize-mobile-dark.png',fullPage:true});
        check(errors.length===0,errors.join('; '));
        return {synthetic:true,combinations,toggles:true,colorGestureCommands:colors.length,colorAutoApply:true,sounds:9,removedObjectModes:true,errors};
    }finally{
        if(await page.locator('#screen-stop').isEnabled())await page.locator('#screen-stop').click();
        if(await page.locator('#back-to-robots').isVisible())await page.locator('#back-to-robots').click();
    }
}
