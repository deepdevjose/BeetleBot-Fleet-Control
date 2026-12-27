async (page) => {
  const check=(value,message)=>{if(!value)throw Error(message);};
  const browser=page.context().browser(),contexts=[],clients=[];
  await page.goto('http://127.0.0.1:8765/');await page.locator('#startup-loader').waitFor({state:'hidden'});
  const errors=[];
  await page.evaluate(async()=>{if(owned)await leaveControl();});
  async function visitor(){
    const context=await browser.newContext({viewport:{width:390,height:844},locale:'es'});contexts.push(context);
    const client=await context.newPage();clients.push(client);client.on('pageerror',error=>errors.push(error.message));
    await client.goto('http://127.0.0.1:8765/');await client.locator('#startup-loader').waitFor({state:'hidden'});
    await client.waitForFunction(()=>!!user);return client;
  }
  const go=async(client,id)=>{await client.locator(`.gallery-dot[data-select="${id}"]`).click();await client.locator('#navigate-control').click();await client.waitForFunction(()=>document.body.dataset.view==='control');};
  try{
    const a=await visitor(),b=await visitor();
    await Promise.all([a.locator('#navigate-control').click(),b.locator('#navigate-control').click()]);
    await a.waitForFunction(()=>!claimPending);await b.waitForFunction(()=>!claimPending);
    const state=await Promise.all([a,b].map(client=>client.evaluate(()=>currentView)));
    check(state.filter(view=>view==='control').length===1,'Exactly one concurrent claimant must enter');
    const winner=state[0]==='control'?a:b,loser=winner===a?b:a;
    await loser.evaluate(()=>{location.hash='control/BB-001';});
    await loser.waitForFunction(()=>document.body.dataset.view==='gallery'&&!location.hash);
    await loser.evaluate(async()=>{await connect();try{await request('CLAIM',{robot_id:'BB-001'});throw Error('Busy claim accepted');}catch(error){if(!error.message.includes('operador'))throw error;}finally{closeControlSocket();}});
    await winner.locator('#back-to-robots').click();
    await loser.waitForFunction(()=>!document.getElementById('navigate-control').disabled);
    await go(a,'BB-001');await go(b,'BB-002');
    const c=await visitor(),d=await visitor(),fifth=await visitor();
    await go(c,'BB-003');await go(d,'BB-004');
    await fifth.waitForFunction(()=>fleet.robots.every(robot=>!!robot.owner));
    check(await fifth.locator('#navigate-control').isDisabled(),'Fifth visitor must see busy controls disabled');
    check(await fifth.locator('.fleet-card .card-state').allTextContents().then(values=>values.every(value=>value==='Ocupado')),'Every card should show busy');
    await c.close();await fifth.locator('.gallery-dot[data-select="BB-003"]').click();
    await fifth.waitForFunction(()=>!document.getElementById('navigate-control').disabled);
    await go(fifth,'BB-003');
    for(let routine=1;routine<=6;routine++){
      await fifth.locator(`.routine-list [data-routine="${routine}"]`).click();
      await fifth.waitForFunction(value=>fleet.robots.find(robot=>robot.id===owned)?.routine===value,routine);
    }
    for(const value of [0,1,2,3])await fifth.locator(`.control-panel [data-effect="SYMBOL"][data-value="${value}"]`).click();
    await fifth.locator('#screen-stop').click();
    await fifth.locator('[data-control-tab="modes"]').click();
    for(const mode of ['LINE','AVOID','FOLLOW','LIGHT']){
      await fifth.locator(`[data-mode="${mode}"]`).click();
      await fifth.waitForFunction(value=>fleet.robots.find(robot=>robot.id===owned)?.mode===value,mode);
    }
    await fifth.locator('#screen-stop').click();
    await fifth.locator('[data-control-tab="effects"]').click();
    for(const effect of ['COLOR','RAINBOW','CHASE','BLINK','OFF','BEEP','MELODY'])await fifth.locator(`[data-effect="${effect}"]`).first().click();
    await fifth.locator('[data-control-tab="sensors"]').click();check((await fifth.locator('#sensor-distance').textContent()).includes('32'),'Sensors must remain available');
    await fifth.locator('#back-to-robots').click();
    await fifth.waitForFunction(()=>document.body.dataset.view==='gallery');
    let visualCombinations=0;
    for(const size of [{width:390,height:844},{width:1440,height:1000},{width:844,height:390},{width:320,height:740}]){
      await fifth.setViewportSize(size);
      for(const language of ['es','en','zh-CN']){
        await fifth.locator('#language').selectOption(language);
        for(const theme of ['light','dark']){
          await fifth.evaluate(value=>{I18N.setTheme(value);renderPreferences();},theme);
          const geometry=await fifth.evaluate(()=>{const card=document.querySelector('.fleet-card.selected').getBoundingClientRect(),caption=document.querySelector('.fleet-card.selected .card-caption').getBoundingClientRect(),art=document.querySelector('.fleet-card.selected .robot-art').getBoundingClientRect();return {center:card.x+card.width/2,width:innerWidth,height:card.height,overflow:document.documentElement.scrollWidth>innerWidth,artBottom:art.bottom,captionTop:caption.top};});
          check(Math.abs(geometry.center-size.width/2)<2,JSON.stringify(geometry));check(!geometry.overflow,'Horizontal overflow '+JSON.stringify({...size,...geometry}));check(geometry.height>=329,'Card too short');check(geometry.artBottom<=geometry.captionTop+1,'Photo overlaps caption');
          check(await fifth.locator(theme==='dark'?'.institution-logo.logo-dark':'.institution-logo.logo-light').isVisible(),'Theme logo missing');visualCombinations++;
        }
      }
    }
    await fifth.setViewportSize({width:390,height:844});await fifth.locator('#language').selectOption('es');
    await fifth.evaluate(()=>{I18N.setTheme('dark');renderPreferences();});await fifth.waitForFunction(()=>getComputedStyle(document.getElementById('access-menu')).backgroundColor==='rgb(36, 52, 73)');await fifth.screenshot({path:'build/validation/visitors-gallery-dark-synthetic.png',fullPage:true});
    await fifth.evaluate(()=>{I18N.setTheme('light');renderPreferences();});await fifth.screenshot({path:'build/validation/visitors-gallery-light-synthetic.png',fullPage:true});
    await fifth.locator('#access-menu').click();await fifth.locator('#password').fill('synthetic-only');await fifth.locator('#login-submit').click();
    await fifth.waitForFunction(()=>role==='ADMIN'&&controlSocketReady&&!!fleet.accounts);
    check(await fifth.locator('#admin-panel').isVisible(),'Admin dashboard missing');
    check((await fifth.locator('#operator-access').textContent()).includes('device-'),'Dynamic device access missing');
    check(!await fifth.locator('#user option').count(),'Fixed operator choices remain');
    check(errors.length===0,errors.join('\n'));
    return {pass:true,simultaneousClaims:'one winner',fourOwnersFifthBusy:true,closeReleases:true,directRouteGuard:true,allSixRoutines:true,symbols:4,modes:4,visualCombinations,adminPreserved:true,errors};
  }finally{for(const context of contexts)await context.close();}
}
