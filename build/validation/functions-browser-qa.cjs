async(page)=>{
 const errors=[],sent=[];page.on('pageerror',e=>errors.push(e.message));page.on('websocket',socket=>socket.on('framesent',f=>{try{sent.push(JSON.parse(f.payload));}catch{}}));
 await page.reload();await page.waitForFunction(()=>document.querySelectorAll('.fleet-card').length===4&&document.querySelector('#startup-loader').hidden);
 await page.setViewportSize({width:1440,height:1000});await page.locator('#language').selectOption('es');
 if(await page.locator('.control-panel').isVisible()||await page.locator('#robot-functions').isVisible())throw Error('Controller must be hidden in gallery');
 await page.locator('#gallery-next').click();await page.locator('#navigate-control').click();await page.waitForFunction(()=>document.body.dataset.view==='control');
 if(!page.url().endsWith('#control/BB-002')||await page.locator('.robot-selector').isVisible())throw Error('Navigate did not open selected robot');
 if(!await page.locator('[data-mode="LINE"]').isDisabled())throw Error('Guest mode is enabled');
 await page.locator('#remote-activate').click();await page.locator('#user').selectOption('operator01');await page.locator('#login-submit').click();await page.waitForFunction(()=>document.body.dataset.role==='OPERATOR');
 await page.locator('#remote-activate').click();await page.waitForFunction(()=>document.querySelector('#joystick').getAttribute('aria-disabled')==='false');
 for(const mode of ['LINE','AVOID','FOLLOW','LIGHT']){
  await page.locator('button[data-control-tab="modes"]').click();await page.locator(`[data-mode="${mode}"]`).click();await page.waitForFunction(code=>document.querySelector(`[data-mode="${code}"]`).getAttribute('aria-pressed')==='true',mode);
  const before=sent.filter(d=>d.action==='LEASE').length;await page.locator('button[data-control-tab="sensors"]').click();await page.waitForTimeout(650);
  if(sent.filter(d=>d.action==='LEASE').length<=before)throw Error('Changing tab stopped mode renewal '+mode);
 }
 if(!(await page.locator('#sensor-distance').innerText()).includes('32'))throw Error('Distance missing');
 await page.locator('#screen-stop').click();await page.waitForTimeout(650);if(!(await page.locator('#mode-state').innerText()).includes('manual'))throw Error('STOP did not end mode');
 await page.locator('button[data-control-tab="effects"]').click();await page.locator('#rgb-color').evaluate(el=>{el.value='#35b487';el.dispatchEvent(new Event('input',{bubbles:true}));});
 for(const effect of ['COLOR','RAINBOW','CHASE','BLINK','OFF','MELODY'])await page.locator(`[data-effect="${effect}"]`).click();
 await page.locator('#buzzer-note').selectOption('440');await page.locator('[data-effect="BEEP"]:not([data-value])').click();await page.locator('[data-effect="BEEP"][data-value="0"]').click();
 await page.locator('#head-angle').evaluate(el=>{el.value='30';el.dispatchEvent(new Event('input',{bubbles:true}));el.dispatchEvent(new Event('change',{bubbles:true}));});
 await page.locator('#matrix-brightness').evaluate(el=>{el.value='12';el.dispatchEvent(new Event('input',{bubbles:true}));el.dispatchEvent(new Event('change',{bubbles:true}));});
 for(const value of ['0','1','2','3'])await page.locator(`[data-effect="SYMBOL"][data-value="${value}"]`).click();
 for(const index of ['0','7','63'])await page.locator(`[data-pixel="${index}"]`).click();
 const beforeKey=sent.length;await page.locator('[data-pixel="0"]').press('ArrowLeft');await page.waitForTimeout(180);if(sent.slice(beforeKey).some(d=>d.action==='MOVE'||d.action==='DRIVE'))throw Error('Matrix keyboard moved robot');
 await page.locator('#matrix-apply').click();await page.waitForTimeout(100);
 if(!sent.some(d=>d.action==='EFFECT'&&d.effect==='MATRIX'&&d.pixels==='8100000000000001'))throw Error('Matrix bitmap encoding incorrect');
 await page.locator('#matrix-clear').click();if(await page.locator('[data-pixel][aria-pressed="true"]').count())throw Error('Matrix clear failed');
 for(const routine of ['1','2','3','4','5','6']){await page.locator(`[data-routine="${routine}"]`).click();await page.waitForTimeout(550);await page.locator('#screen-stop').click();await page.waitForTimeout(550);}
 for(const code of ['COLOR','RAINBOW','CHASE','BLINK','OFF','BEEP','MELODY','SYMBOL','MATRIX','SERVO','BRIGHTNESS'])if(!sent.some(d=>d.action==='EFFECT'&&d.effect===code))throw Error('Missing effect '+code);
 if(!sent.some(d=>d.action==='EFFECT'&&d.effect==='COLOR'&&d.value===0x35b487))throw Error('Color value incorrect');
 if(!sent.some(d=>d.action==='EFFECT'&&d.effect==='BEEP'&&d.value===440&&d.duration_ms===200))throw Error('Tone value incorrect');
 let combinations=0;
 for(const width of [1440,390]){await page.setViewportSize({width,height:width===390?844:1000});for(const language of ['es','en','zh-CN']){await page.locator('#language').selectOption(language);for(const theme of ['light','dark']){
  if(await page.locator('html').getAttribute('data-theme')!==theme)await page.locator('#theme-toggle').click();
  for(const tab of ['drive','modes','effects','sensors']){await page.locator(`button[data-control-tab="${tab}"]`).click();if(await page.evaluate(()=>document.documentElement.scrollWidth>innerWidth))throw Error('Overflow '+width+language+theme+tab);}
  combinations++;
  if(width===1440&&language==='es'&&theme==='light'){await page.locator('button[data-control-tab="modes"]').click();await page.screenshot({path:'output/playwright/functions-control-es-light-desktop-synthetic.png',fullPage:true});}
  if(width===390&&language==='zh-CN'&&theme==='dark'){await page.locator('button[data-control-tab="effects"]').click();await page.screenshot({path:'output/playwright/functions-effects-zh-dark-mobile-synthetic.png',fullPage:true});}
 }}}
 await page.locator('button[data-control-tab="modes"]').click();await page.locator('[data-mode="LINE"]').click();await page.waitForTimeout(650);await page.locator('#back-to-robots').click();await page.waitForFunction(()=>document.body.dataset.view==='gallery');await page.waitForTimeout(650);
 const state=await (await page.request.get('http://127.0.0.1:8765/api/fleet')).json();const reserved=state.robots.find(r=>r.id==='BB-002');if(reserved.owner!=='operator01'||!reserved.locked||reserved.mode!=='MANUAL')throw Error('Back must stop/lock while retaining reservation');
 await page.locator('#navigate-control').click();await page.locator('button[data-control-tab="drive"]').click();await page.locator('#remote-activate').click();await page.waitForFunction(()=>document.querySelector('#joystick').getAttribute('aria-disabled')==='false');
 await page.reload();await page.waitForFunction(()=>document.body.dataset.role==='OPERATOR'&&document.body.dataset.view==='control');if(!(await page.locator('#screen-robot').innerText()).includes('BB-002'))throw Error('Deep link lost selected robot');
 await page.locator('#logout').click();await page.locator('#access-menu').click();await page.locator('#login-admin-toggle').click();await page.locator('#password').fill('synthetic-only');await page.locator('#login-submit').click();await page.waitForFunction(()=>document.body.dataset.role==='ADMIN');
 if(!await page.locator('#admin-panel').isVisible()||!await page.locator('.fleet-summary').isVisible()||await page.locator('.control-tabs').isVisible())throw Error('Admin UI changed');
 await page.locator('button[data-release="BB-002"]').click();await page.waitForTimeout(600);await page.locator('#logout').click();
 if(errors.length)throw Error(errors.join(';'));
 return{source:'synthetic UI fixture',navigate:true,modes:4,effects:11,routines:6,sensorReadings:true,matrixBitmap:true,keyboardDoesNotDriveFromEditor:true,backStopsAndLocks:true,reservationRetained:true,deepLinkReload:true,adminPreserved:true,languageThemeViewportCombinations:combinations,consoleErrors:errors.length,motorCommandsToPhysicalRobots:0};
}
