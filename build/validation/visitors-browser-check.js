async (page) => {
  await page.setViewportSize({width:390,height:844});
  await page.goto('http://127.0.0.1:8765/');
  await page.locator('#startup-loader').waitFor({state:'hidden'});
  await page.locator('#language').selectOption('es');
  await page.screenshot({path:'build/validation/visitors-mobile-light.png'});
  await page.locator('#theme-toggle').click();
  await page.screenshot({path:'build/validation/visitors-mobile-dark.png'});
  await page.locator('#navigate-control').click();
  await page.waitForFunction(()=>document.body.dataset.view==='control');
  await page.screenshot({path:'build/validation/visitors-mobile-controller.png',fullPage:true});
  return {view:await page.locator('body').getAttribute('data-view'),routines:await page.locator('.routine-list [data-routine]:visible').count(),symbols:await page.locator('.control-panel [data-effect=SYMBOL]:visible').count(),error:await page.locator('#notice').textContent()};
}
