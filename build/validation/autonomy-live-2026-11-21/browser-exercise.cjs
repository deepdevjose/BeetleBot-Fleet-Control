async page => {
    await page.evaluate(() => {
        window.autonomyTrace = [];
        const send = WebSocket.prototype.send;
        WebSocket.prototype.send = function(raw) {
            try {
                const d = JSON.parse(raw);
                if(['MODE','STOP','LEASE','RELEASE'].includes(d.action))
                    window.autonomyTrace.push({at:performance.now(), action:d.action, mode:d.mode});
            } catch {}
            return send.call(this, raw);
        };
    });
    // Reconnect after the workstation returns from its normal Wi-Fi network.
    await page.reload();
    await page.getByRole('button', {name:'Drive BB-001'}).click();
    await page.waitForFunction(() => document.body.dataset.view === 'control');
    await page.evaluate(() => {
        window.autonomyTrace = [];
        const send = WebSocket.prototype.send;
        WebSocket.prototype.send = function(raw) {
            try {
                const d = JSON.parse(raw);
                if(['MODE','STOP','LEASE','RELEASE'].includes(d.action))
                    window.autonomyTrace.push({at:performance.now(),action:d.action,mode:d.mode});
            } catch {}
            return send.call(this,raw);
        };
    });
    const checks = [];
    try {
        for(const [label, mode] of [
            ['Follow an object Keep a distance from the object ahead.', 'FOLLOW'],
            ['Avoid obstacles Look for a clear path.', 'AVOID']
        ]) {
            await page.getByRole('button', {name:label, exact:true}).click();
            await page.waitForTimeout(2200);
            checks.push(await page.evaluate(() => ({running, control:hasControl(),
                robot:fleet.robots.find(r=>r.id==='BB-001'),trace:window.autonomyTrace})));
            if(checks.at(-1).robot.mode !== mode) throw Error('Mode did not persist: '+mode);
            await page.getByRole('button', {name:'Stop', exact:true}).first().click();
            await page.waitForTimeout(400);
        }
        await page.screenshot({path:'output/playwright/autonomy-live-desktop.png', fullPage:true});
        return checks;
    } finally {
        const stop = page.getByRole('button', {name:'Stop', exact:true}).first();
        if(await stop.isEnabled()) await stop.click();
        await page.getByRole('button', {name:'Finish driving', exact:true}).first().click();
    }
}
