const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');

async function main() {
    const nodes = new Map(), timers = new Set(), sockets = [];
    let sessionCalls = 0, revision = 0, serverMs = 1000, conflict = false, stopping = false;
    const robots = [1, 2, 3, 4].map(i => ({
        id: `BB-00${i}`, owner: '', online: true, controllable: true,
        stop_pending: false, locked: false, routines: 63, differential: true, servo_limit:27,
        sensors:{ready:true,servo_settled:false,distance_cm:null,servo_deg:0}
    }));
    function node(id) {
        if (!nodes.has(id)) nodes.set(id, {
            value: '', textContent: '', innerHTML: '', hidden: true, disabled: false,
            dataset: {}, options: [], style: {setProperty() {}},
            classList: {remove() {}, add() {}, toggle() {}},
            setAttribute() {}, addEventListener() {}, focus() {}
        });
        return nodes.get(id);
    }
    function snapshot() {
        return structuredClone({type: 'FLEET', server_ms: ++serverMs,
            ownership_revision: revision, robots});
    }
    class Socket {
        static OPEN = 1;
        constructor() {
            this.readyState = 0;
            sockets.push(this);
            queueMicrotask(() => {this.readyState = 1; this.onopen();});
        }
        emit(data) {this.onmessage({data: JSON.stringify(data)});}
        send(raw) {
            const data = JSON.parse(raw);
            queueMicrotask(() => {
                if (data.action === 'AUTH') {
                    this.emit({type: 'AUTH_OK', server_ms: ++serverMs});
                    return;
                }
                if (data.action === 'PING') {
                    this.emit({type: 'PONG', request: data.sequence, server_ms: ++serverMs});
                    return;
                }
                const stale = snapshot(), robot = robots.find(r => r.id === data.robot_id);
                let result = 'OK';
                if (data.action === 'CLAIM') {
                    robot.owner = stopping ? '' : conflict ? 'device-other' : 'device-1';
                    robot.stop_pending = stopping;
                    robot.controllable = !stopping;
                    ++revision;
                    if (conflict) result = 'ROBOT_ALREADY_ASSIGNED';
                    if (stopping) result = 'ROBOT_UNAVAILABLE';
                } else if (data.action === 'RELEASE') {
                    robot.owner = '';
                    robot.stop_pending = true;
                    robot.controllable = false;
                    ++revision;
                    result = 'STOP_REQUESTED';
                }
                this.emit({type: 'RESULT', request: data.sequence, result,
                    server_ms: ++serverMs, ownership_revision: revision,
                    robot_id: robot.id, owner: robot.owner, locked: robot.locked,
                    stop_pending: robot.stop_pending, controllable: robot.controllable});
                // A queued fleet update from before CLAIM/RELEASE arrives after
                // the priority response. It must never undo committed ownership.
                this.emit(stale);
                if (stopping) {
                    stopping = false;
                    setTimeout(() => {
                        robot.stop_pending = false;
                        robot.controllable = true;
                        ++revision;
                        this.emit(snapshot());
                    }, 25);
                }
                if (data.action === 'RELEASE') {
                    robot.stop_pending = false;
                    robot.controllable = true;
                    ++revision;
                    this.emit(snapshot());
                }
            });
        }
        close() {
            this.readyState = 3;
            queueMicrotask(() => this.onclose());
        }
    }
    const context = {
        document: {hidden: false, body: {setAttribute() {}},
            documentElement: {setAttribute() {}}, getElementById: node,
            querySelector: () => null, querySelectorAll: () => [], addEventListener() {}},
        window: {addEventListener() {}, scrollTo() {}},
        location: {protocol: 'http:', host: '192.168.4.1', hash: '', pathname: '/', search: ''},
        history: {replaceState() {}}, innerWidth: 1440, performance,
        AbortController, TypeError, Error, Map, WebSocket: Socket,
        setInterval: () => 1,
        setTimeout(callback, delay) {
            const timer = setTimeout(() => {timers.delete(timer); callback();}, delay);
            timers.add(timer);
            return timer;
        },
        clearTimeout(timer) {clearTimeout(timer); timers.delete(timer);},
        fetch: async path => ({ok: true, json: async () => {
            if (path === '/api/fleet') return snapshot();
            if (path === '/api/session') {
                ++sessionCalls;
                return {authenticated: true, user: 'device-1', role: 'OPERATOR', server_ms: ++serverMs};
            }
            assert.equal(path, '/api/me');
            return {ws_ticket: 'ticket', server_ms: ++serverMs};
        }})
    };
    let hash = '';
    Object.defineProperty(context.location, 'hash', {
        get: () => hash,
        set: value => {hash = value && !value.startsWith('#') ? '#' + value : value;}
    });
    vm.createContext(context);
    const run = source => vm.runInContext(source, context);
    try {
        run(fs.readFileSync('web/i18n.js', 'utf8'));
        run(fs.readFileSync('web/app.js', 'utf8'));
        await new Promise(setImmediate);
        const initialCalls = sessionCalls;
        await Promise.all(Array.from({length: 10}, () => run('ensureSession()')));
        assert.equal(sessionCalls, initialCalls + 1, 'Concurrent entry shares a single browser session request');
        for (let attempt = 0; attempt < 30; ++attempt) {
            await run('driveSelectedRobot()');
            assert.equal(run('owned'), 'BB-001');
            assert.equal(run('currentView'), 'control', 'A stale pre-claim FLEET must not eject the driver');
            assert.equal(run('hasControl()'), true);
            assert.equal(node('sensor-head').textContent,'—','A homing head must not be displayed as a measured center');
            assert.equal(Number(node('head-angle').min),-27);
            assert.equal(Number(node('head-angle').max),27);
            await run('leaveControl()');
            assert.equal(run('owned'), '');
            assert.equal(run('currentView'), 'gallery');
            assert.equal(node('navigate-control').disabled, false, 'The next driver can enter after STOP confirmation');
        }
        assert.equal(sockets.length, 1, 'Release and re-entry reuse the authenticated socket');
        stopping = true;
        await run('driveSelectedRobot()');
        assert.equal(run('currentView'), 'control', 'The original click waits for a pending STOP instead of requiring a retry');
        await run('leaveControl()');
        conflict = true;
        await run('driveSelectedRobot()');
        assert.equal(run('owned'), '');
        assert.equal(run('currentView'), 'gallery', 'A losing simultaneous claimant cannot enter control');
        assert.equal(sockets.length, 1, 'A denied claim does not destroy the connection');
        sockets[0].close();
        await new Promise(setImmediate);
        assert.equal(run('controlSocketReady'), false);
        await run('connect()');
        assert.equal(run('controlSocketReady'), true, 'Connection recovers without reloading the document');
        sockets[0].emit({type: 'FLEET', robots: [], server_ms: 999999, ownership_revision: 999999});
        assert.equal(run('fleet.robots.length'), 4, 'Old socket callbacks cannot replace current state');
        sockets[1].readyState=3;
        sockets[1].onclose({code:4001});
        assert.equal(run('connectionReplaced'),true);
        assert.equal(run('controlSocketReady'),false);
        assert.equal(timers.has(run('reconnect')),false,'A replaced tab must not start a takeover loop');
        conflict=false;robots[0].owner='';robots[0].stop_pending=false;
        await new Promise(setImmediate);
        await run('refreshPublic()');
        await run('driveSelectedRobot()');
        const idleSocket=sockets.at(-1),beforeIdleCalls=sessionCalls;
        robots[0].owner='';robots[0].stop_pending=true;
        idleSocket.emit({...snapshot(),control_expired:true});
        await new Promise(setImmediate);
        assert.equal(run('currentView'),'gallery');assert.equal(run('owned'),'');
        assert.equal(run('user'),'');assert.equal(run('controlSocketReady'),false);
        assert.equal(timers.has(run('reconnect')),false,'Idle expiry cannot reconnect and claim in a loop');
        assert.equal(sessionCalls,beforeIdleCalls,'A fresh session waits for a deliberate Drive action');
        robots[0].stop_pending=false;robots[0].controllable=true;
        await run('refreshPublic()');
        await run('driveSelectedRobot()');
        assert.equal(run('currentView'),'control','Drive starts a new session after expiry without reloading');
        assert.ok(sessionCalls>beforeIdleCalls);
        console.log('Ownership UI: 30 claim/release cycles, stale fleet ordering, duplicate session requests, conflicts and socket recovery passed');
    } finally {
        run('closeControlSocket()');
        for (const timer of timers) clearTimeout(timer);
    }
}
main().catch(error => {console.error(error); process.exitCode = 1;});
