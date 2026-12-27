async (page)=>{
 await page.goto('http://127.0.0.1:8765/');await page.locator('#startup-loader').waitFor({state:'hidden'});
 const findings=[];
 for(const size of [{width:390,height:844},{width:1440,height:1000},{width:844,height:390},{width:320,height:740}]){
  await page.setViewportSize(size);
  findings.push(await page.evaluate(()=>({width:innerWidth,scroll:document.documentElement.scrollWidth,offenders:[...document.querySelectorAll('body *')].filter(e=>{const r=e.getBoundingClientRect();return r.width&&r.right>innerWidth+1&&!e.closest('#fleet')}).map(e=>[e.tagName,e.id,e.className,Math.round(e.getBoundingClientRect().right)]).slice(0,10)})));
 }
 return findings;
}
