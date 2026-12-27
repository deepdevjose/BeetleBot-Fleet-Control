async (page)=>{
 const check=(value,message)=>{if(!value)throw Error(message);};
 const errors=[];page.on('pageerror',error=>errors.push(error.message));page.on('console',message=>{if(message.type()==='error')errors.push(message.text());});
 await page.goto('http://192.168.4.1/');await page.locator('#startup-loader').waitFor({state:'hidden'});
 await page.waitForFunction(()=>user.startsWith('device-'));
 check(await page.locator('#navigate-control').isDisabled(),'Unavailable robot can enter controls');
 await page.evaluate(()=>{location.hash='control/BB-001';});await page.waitForFunction(()=>!location.hash&&currentView==='gallery');
 let combinations=0;
 for(const size of [{width:390,height:844},{width:1440,height:1000}]){
  await page.setViewportSize(size);
  for(const language of ['es','en','zh-CN']){
   await page.locator('#language').selectOption(language);
   for(const theme of ['light','dark']){
    await page.evaluate(value=>{I18N.setTheme(value);renderPreferences();},theme);
    check(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),'Horizontal overflow');
    check(await page.locator(theme==='dark'?'.institution-logo.logo-dark':'.institution-logo.logo-light').isVisible(),'Logo missing');
    combinations++;
   }
  }
 }
 await page.setViewportSize({width:390,height:844});await page.locator('#language').selectOption('es');
 await page.evaluate(()=>{I18N.setTheme('dark');renderPreferences();});
 await page.waitForFunction(()=>getComputedStyle(document.getElementById('access-menu')).backgroundColor==='rgb(36, 52, 73)');
 await page.screenshot({path:'build/validation/visitors-gallery-dark-live.png',fullPage:true});
 await page.locator('#access-menu').click();await page.locator('#password').fill('admin'+String.fromCharCode(32)+'123');await page.locator('#login-submit').click();
 await page.waitForFunction(()=>role==='ADMIN'&&controlSocketReady&&!!fleet.sessions);
 check(await page.locator('#admin-panel').isVisible(),'Admin missing');
 await page.waitForFunction(()=>performance.now()-lastPong<150&&fleet.sessions?.length>0);
 await page.screenshot({path:'build/validation/visitors-admin-live.png',fullPage:true});
 await page.locator('#logout').click();await page.waitForFunction(()=>role==='OPERATOR'&&user.startsWith('device-'));
 check(errors.length===0,errors.join('\n'));
 return {pass:true,automaticVisitor:true,unavailableBlocked:true,directRouteGuard:true,adminLoginAndLogout:true,languageThemeViewportCombinations:combinations,errors};
}
