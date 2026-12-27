async(page)=>{
 const errors=[];page.on('pageerror',e=>errors.push(e.message));page.on('console',m=>{if(m.type()==='error')errors.push(m.text());});
 await page.goto('http://192.168.4.1/');await page.waitForFunction(()=>document.querySelectorAll('.fleet-card').length===4&&document.querySelector('#startup-loader').hidden);
 await page.locator('#language').selectOption('es');if(await page.locator('html').getAttribute('data-theme')!=='light')await page.locator('#theme-toggle').click();
 await page.setViewportSize({width:1440,height:1000});if(await page.locator('.control-panel').isVisible())throw Error('Gallery still shows remote');await page.screenshot({path:'output/playwright/functions-gallery-es-light-live.png',fullPage:true});
 await page.locator('#navigate-control').click();await page.waitForFunction(()=>document.body.dataset.view==='control');if(!page.url().includes('#control/BB-001'))throw Error('Wrong route');
 let checks=0;for(const width of [1440,390]){await page.setViewportSize({width,height:width===390?844:1000});for(const language of ['es','en','zh-CN']){await page.locator('#language').selectOption(language);for(const theme of ['light','dark']){
  if(await page.locator('html').getAttribute('data-theme')!==theme)await page.locator('#theme-toggle').click();
  for(const tab of ['drive','modes','effects','sensors']){await page.locator(`button[data-control-tab="${tab}"]`).click();if(await page.evaluate(()=>document.documentElement.scrollWidth>innerWidth))throw Error('Overflow '+width+language+theme+tab);}
  checks++;
 }}}
 await page.locator('#language').selectOption('es');await page.locator('button[data-control-tab="modes"]').click();if(!await page.locator('[data-mode="LINE"]').isDisabled())throw Error('Guest can start mode');await page.screenshot({path:'output/playwright/functions-modes-es-mobile-live.png',fullPage:true});
 await page.locator('button[data-control-tab="effects"]').click();if(!await page.locator('#matrix-apply').isDisabled())throw Error('Guest can send effect');await page.screenshot({path:'output/playwright/functions-effects-es-mobile-live.png',fullPage:true});
 await page.locator('#back-to-robots').click();await page.waitForFunction(()=>document.body.dataset.view==='gallery');if(errors.length)throw Error(errors.join(';'));
 return{source:'real ESP32 gateway',navigate:true,back:true,panes:4,languageThemeViewportCombinations:checks,guestCommandsDisabled:true,consoleErrors:errors.length,motorCommandsSent:0};
}
