async page => {
    let stage='startup';
    const errors = [];
    page.on('pageerror', error => errors.push(error.message));
    let socketOpens = 0;
    page.on('websocket', () => ++socketOpens);
    await page.goto('http://192.168.4.1/');
    await page.waitForFunction(() => user && fleet?.robots[0].controllable);
    const identity = await page.evaluate(() => user);
    const competitorContext = await page.context().browser().newContext();
    const other = await competitorContext.newPage();
    const durations = [];
    try {
        stage='second browser load';
        await other.goto('http://192.168.4.1/');
        await other.waitForFunction(() => user && fleet?.robots[0].controllable);
        stage='first browser claim';
        await page.locator('#navigate-control').click();
        await page.waitForFunction(() => currentView === 'control' && hasControl());
        stage='other sees busy';
        await other.waitForFunction(() => fleet?.robots[0].owner && document.querySelector('#navigate-control').disabled);
        stage='first release';
        await page.locator('#back-to-robots').click();
        await other.waitForFunction(() => !document.querySelector('#navigate-control').disabled);
        stage='second claim';
        await other.locator('#navigate-control').click();
        await other.waitForFunction(() => currentView === 'control' && hasControl());
        await page.waitForFunction(() => document.querySelector('#navigate-control').disabled);
        await other.locator('#back-to-robots').click();
        await page.waitForFunction(() => !document.querySelector('#navigate-control').disabled);
        for (let i = 0; i < 10; ++i) {
            stage='cycle '+i;
            const start = Date.now();
            await page.locator('#navigate-control').click();
            await page.waitForFunction(() => currentView === 'control' && hasControl());
            if (await page.evaluate(() => owned) !== 'BB-001') throw Error('Wrong owner');
            await page.locator('#back-to-robots').click();
            await page.waitForFunction(() => currentView === 'gallery' && !document.querySelector('#navigate-control').disabled);
            durations.push(Date.now() - start);
        }
        const socketsBeforeReload = socketOpens;
        if (socketsBeforeReload !== 1) throw Error('Repeated entry opened '+socketsBeforeReload+' sockets');
        // Browser reload during ownership must recover with the same cookie.
        await page.locator('#navigate-control').click();
        await page.waitForFunction(() => currentView === 'control');
        stage='reload recovery';
        await page.reload();
        await page.waitForFunction(() => user && !document.querySelector('#navigate-control').disabled);
        if (await page.evaluate(() => user) !== identity) throw Error('Reload changed browser identity');
        await page.locator('#navigate-control').click();
        await page.waitForFunction(() => currentView === 'control' && hasControl());
        await page.locator('#back-to-robots').click();
        await page.waitForFunction(() => currentView === 'gallery' && !document.querySelector('#navigate-control').disabled);
        await page.screenshot({path:'output/playwright/gateway-s3-after-release.png'});
        if (errors.length) throw Error(errors.join(', '));
        return {source:'physical ESP32-S3 gateway and BB-001',cycles:10,
            cycleMs:durations,exclusiveBetweenBrowsers:true,reloadRecovery:true,
            sameCookie:true,socketsForRepeatedEntry:socketsBeforeReload,motorCommandsSent:0,errors};
    } catch(error) {
        const state=await page.evaluate(()=>({user,owned,currentView,controlSocketReady,lastPongAge:performance.now()-lastPong,lastFleetAge:performance.now()-lastFleet,notice:document.querySelector('#notice').textContent,robots:fleet?.robots.map(r=>({id:r.id,owner:r.owner,ok:r.controllable}))}));
        throw Error(stage+' '+error.message+' '+JSON.stringify(state));
    } finally {
        await page.evaluate(() => leaveControl());
        await other.evaluate(() => leaveControl()).catch(() => {});
        await competitorContext.close();
    }
}
