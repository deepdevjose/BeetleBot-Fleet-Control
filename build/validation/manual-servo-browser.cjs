async page => {
    const errors = [], commands = [];
    page.on('pageerror', error => errors.push(error.message));
    const state = {instance:'test-fixture',revision:1,connected:false,port:'',current_us:null,target_us:null,output_enabled:false,error:'',stable:false,pulse_available:false};
    await page.route('**/api/**', async route => {
        const request = route.request(), path = new URL(request.url()).pathname;
        if (path === '/api/ports') return route.fulfill({json:[{path:'/dev/ttyUSB0',label:'USB simulado para pruebas'}]});
        if (request.method() === 'POST') {
            const data = request.postDataJSON();
            if (path === '/api/connect') Object.assign(state,{connected:true,port:data.port,current_us:827,target_us:827,stable:true});
            if (path === '/api/pulse') {
                if (data.revision !== state.revision) return route.fulfill({status:400,json:{error:'Conexión cambiada'}});
                commands.push(data.pulse_us);
                Object.assign(state,{current_us:data.pulse_us,target_us:data.pulse_us,output_enabled:true,stable:true,pulse_available:true});
            }
            if (path === '/api/off') {++state.revision;state.output_enabled=false;}
            if (path === '/api/disconnect') {++state.revision;state.connected=false;}
        }
        return route.fulfill({json:state});
    });
    await page.reload();
    await page.getByRole('button',{name:'Conectar robot',exact:true}).click();
    await page.waitForFunction(()=>document.querySelector('#status').textContent.includes('Conectado'));
    if(await page.locator('#actual').textContent()!=='—')throw Error('Boot position was presented as an applied pulse');
    if(!await page.getByRole('button',{name:'Marcar centro',exact:true}).isDisabled())throw Error('Unpowered boot allowed a false center mark');
    if (commands.length) throw Error('Connect moved the servo');
    for (const [value,name] of [[900,'Marcar izquierda'],[827,'Marcar centro'],[700,'Marcar derecha']]) {
        await page.getByRole('spinbutton',{name:'Pulso objetivo'}).fill(String(value));
        await page.getByRole('spinbutton',{name:'Pulso objetivo'}).blur();
        await page.waitForFunction(value=>document.querySelector('#actual').textContent===value+' µs',value);
        await page.getByRole('button',{name,exact:true}).click();
    }
    const report=await page.getByRole('textbox',{name:'Valores de izquierda, centro y derecha'}).inputValue();
    if (report!=='Izquierda: 900 µs\nCentro: 827 µs\nDerecha: 700 µs') throw Error('Wrong marker export '+report);
    if (await page.getByRole('button',{name:'Copiar valores',exact:true}).isDisabled()) throw Error('Copy remained disabled');
    const beforeReload=commands.length;
    await page.reload();
    await page.waitForFunction(()=>document.querySelector('#actual').textContent==='700 µs');
    if (commands.length!==beforeReload) throw Error('Reload moved the servo');
    if (await page.locator('#result').inputValue()!==report) throw Error('Markers were lost on reload');
    await page.getByRole('button',{name:'Desactivar servo',exact:true}).click();
    await page.waitForFunction(()=>document.querySelector('#motion').textContent==='Señal desactivada.');
    for (const width of [1280,390]) {
        await page.setViewportSize({width,height:width===390?844:1000});
        if (await page.evaluate(()=>document.documentElement.scrollWidth>innerWidth)) throw Error('Horizontal overflow at '+width);
        await page.screenshot({path:'output/playwright/manual-servo-'+width+'.png',fullPage:true});
    }
    await page.getByRole('button',{name:'Borrar marcas',exact:true}).click();
    if (errors.length) throw Error(errors.join(', '));
    await page.unroute('**/api/**');
    await page.reload();
    return {source:'mocked serial API in Chromium',explicitPulseCommands:commands,connectAndReloadSendNoPulse:true,markerCaptureAndPersistence:true,off:true,responsiveWidths:[1280,390],pageErrors:errors};
}
