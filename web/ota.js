/** Administrator firmware upload. Authorization is enforced by the gateway. */
'use strict';
(() => {
    const parent = document.getElementById('admin-panel');
    if (!parent) return;
    const section = document.createElement('section');
    section.className = 'panel';
    section.innerHTML = `
        <h3>Gateway firmware update</h3>
        <p>Switch off all robots and end any demonstration before updating.
        Select BFCS_Gateway.ino.bin from the gateway build. Keep gateway power connected.</p>
        <form id="firmware-form">
            <label>Application firmware (.bin)
                <input id="firmware-file" type="file" accept=".bin,application/octet-stream" required>
            </label>
            <button class="primary" type="submit">Upload and restart gateway</button>
        </form>
        <progress id="firmware-progress" max="100" value="0" aria-label="Firmware upload progress"></progress>
        <p id="firmware-feedback" role="status" aria-live="polite"></p>`;
    parent.appendChild(section);
    const form = section.querySelector('form');
    const input = section.querySelector('input');
    const button = section.querySelector('button');
    const progress = section.querySelector('progress');
    const feedback = section.querySelector('[role="status"]');
    form.addEventListener('submit', async event => {
        event.preventDefault();
        const file = input.files[0];
        if (!file) return;
        if (!file.name.endsWith('.bin') || file.size < 256 || file.size > 3 * 1024 * 1024) {
            feedback.textContent = 'Select a gateway application binary of at most 3 MiB.';
            return;
        }
        button.disabled = input.disabled = true;
        progress.value = 0;
        try {
            const identity = await fetch('/api/me', {cache: 'no-store'}).then(r => r.json());
            if (!identity.authenticated || identity.role !== 'ADMIN') throw Error('Administrator login required.');
            feedback.textContent = 'Uploading firmware. Keep this page open.';
            const request = new XMLHttpRequest();
            request.open('POST', '/api/firmware');
            request.timeout = 125000;
            request.setRequestHeader('Content-Type', 'application/octet-stream');
            request.setRequestHeader('X-BFCS', '1');
            request.upload.onprogress = event => {
                if (event.lengthComputable) progress.value = event.loaded * 100 / event.total;
                if (progress.value === 100) feedback.textContent = 'Validating firmware…';
            };
            const result = await new Promise((resolve, reject) => {
                request.onload = () => {
                    let body;
                    try { body = JSON.parse(request.responseText); }
                    catch { reject(Error('Unexpected server response.')); return; }
                    if (request.status === 200 && body.result === 'UPDATE_ACCEPTED_REBOOTING') resolve(body);
                    else reject(Error(body.result || 'Update rejected.'));
                };
                request.onerror = request.ontimeout = () => reject(Error('Connection lost. Reconnect and check the gateway before retrying.'));
                request.send(file);
            });
            if (result) feedback.textContent = 'Firmware accepted. The gateway is restarting. Reconnect to its Wi-Fi, reload this page and sign in again.';
        } catch (error) {
            feedback.textContent = error.message;
            button.disabled = input.disabled = false;
        }
    });
})();
