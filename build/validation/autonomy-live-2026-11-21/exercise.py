"""Bounded bench check: user confirmed wheels raised; STOP/RELEASE in finally."""
import asyncio, json, os, select, sys, termios, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[3]))
from tools.check_gateway_login import Client
from websockets.asyncio.client import connect

OUT = Path(__file__).resolve().parent
LABEL = sys.argv[1] if len(sys.argv) > 1 else 'diagnostic'
report = {'physical_hardware': True, 'robot': 'BB-001', 'samples': [], 'results': [], 'usb': []}

async def exercise():
    client = Client()
    await asyncio.to_thread(client.request, '/api/session', {})
    me = (await asyncio.to_thread(client.request, '/api/me'))['body']
    offset = me['server_ms'] - time.monotonic()*1000
    fd = os.open('/dev/ttyUSB0', os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
    settings = termios.tcgetattr(fd)
    settings[0] = settings[1] = settings[3] = 0
    settings[2] = termios.CS8|termios.CREAD|termios.CLOCAL
    settings[4] = settings[5] = termios.B115200
    settings[6][termios.VMIN] = settings[6][termios.VTIME] = 0
    termios.tcsetattr(fd, termios.TCSANOW, settings)
    sequence = 0
    stage = 'BASELINE'
    lease = False
    manual = 0
    pending = {}
    pings = {}
    tasks = []
    claimed = False
    started = time.monotonic()
    try:
        async with connect('ws://192.168.4.1/ws', origin='http://192.168.4.1',
                           additional_headers={'Cookie': client.cookie()}, proxy=None,
                           ping_interval=None, open_timeout=5) as ws:
            await ws.send(json.dumps({'version': 1, 'action': 'AUTH', 'ticket': me['ws_ticket']}))
            auth = json.loads(await asyncio.wait_for(ws.recv(), 3))
            assert auth['type'] == 'AUTH_OK'
            offset = auth['server_ms'] - time.monotonic()*1000
            async def send(action, **values):
                nonlocal sequence
                sequence += 1
                n = sequence
                if action == 'PING': pings[n] = time.monotonic()*1000
                await ws.send(json.dumps({'version':1, 'sequence':n,
                    'at_ms':round(time.monotonic()*1000+offset)&0xffffffff, 'action':action, **values}))
                return n
            async def request(action, **values):
                n = sequence+1
                future = asyncio.get_running_loop().create_future()
                pending[n] = future
                await send(action, **values)
                result = await asyncio.wait_for(future, 3)
                report['results'].append({'stage': stage, 'action': action, 'result': result})
                assert result in ('OK', 'ROUTED', 'STOP_REQUESTED'), result
            async def receive():
                nonlocal offset
                async for raw in ws:
                    d = json.loads(raw)
                    if d.get('type') == 'PONG':
                        now = time.monotonic()*1000
                        sent = pings.pop(d.get('request'), now)
                        offset = d['server_ms']+(now-sent)/2-now
                    if d.get('type') == 'RESULT':
                        future = pending.pop(d.get('request'), None)
                        if future and not future.done(): future.set_result(d['result'])
                        elif d['result'] not in ('OK','ROUTED','STOP_REQUESTED'):
                            report.setdefault('unsolicited_results', []).append(d['result'])
                    if d.get('type') == 'FLEET':
                        r = next(r for r in d['robots'] if r['id'] == 'BB-001')
                        report['samples'].append({'stage':stage, 'elapsed_ms':round((time.monotonic()-started)*1000),
                            **{k:r[k] for k in ('mode','movement','sensors','watchdog_stops','ack_sequence','online')}})
            async def heartbeat():
                while True:
                    await send('PING')
                    if lease: await send('LEASE', robot_id='BB-001')
                    if manual: await send('DRIVE', robot_id='BB-001', left=manual, right=manual)
                    await asyncio.sleep(.08)
            async def usb():
                buffer = b''
                last_query = 0
                while True:
                    now = time.monotonic()
                    if now-last_query >= .2:
                        os.write(fd, b'ROBOT STATUS\n')
                        last_query = now
                    try: buffer += os.read(fd, 8192)
                    except BlockingIOError: pass
                    while b'\n' in buffer:
                        line, buffer = buffer.split(b'\n', 1)
                        report['usb'].append({'stage':stage, 'elapsed_ms':round((now-started)*1000),
                            'line':line.decode(errors='replace').strip()})
                    await asyncio.sleep(.01)
            tasks = [asyncio.create_task(receive()), asyncio.create_task(heartbeat()), asyncio.create_task(usb())]
            try:
                await asyncio.sleep(.5)
                await request('CLAIM', robot_id='BB-001')
                claimed = True
                for mode in ('FOLLOW', 'AVOID'):
                    stage = mode
                    await request('MODE', robot_id='BB-001', mode=mode, speed=100, threshold=3000)
                    lease = True
                    await asyncio.sleep(4)
                    lease = False
                    await request('STOP', robot_id='BB-001')
                    stage = 'STOP'
                    await asyncio.sleep(.6)
                for effort in (80, 150):
                    stage = 'MANUAL_'+str(effort)
                    manual = effort
                    await asyncio.sleep(.7)
                    manual = 0
                    await request('STOP', robot_id='BB-001')
                    stage = 'STOP'
                    await asyncio.sleep(.4)
                report['completed'] = True
            finally:
                lease = False
                manual = 0
                stage = 'CLEANUP'
                if claimed:
                    try:
                        await request('STOP', robot_id='BB-001')
                        await request('RELEASE', robot_id='BB-001')
                    except Exception as error: report['cleanup_error'] = repr(error)
                for task in tasks: task.cancel()
                await asyncio.gather(*tasks, return_exceptions=True)
    finally:
        os.close(fd)
        await asyncio.to_thread(client.request, '/api/logout', {})

try: asyncio.run(exercise())
except Exception as error: report['error'] = repr(error)
finally:
    (OUT/(LABEL+'.json')).write_text(json.dumps(report, indent=2)+'\n')
    for stage in ('BASELINE','FOLLOW','AVOID','MANUAL_80','MANUAL_150','STOP'):
        lines = [x['line'] for x in report['usb'] if x['stage']==stage and x['line'].startswith('[ROBOT]')]
        readings = [x for x in report['samples'] if x['stage']==stage]
        print(stage, 'USB:', *list(dict.fromkeys(lines))[:12], sep='\n')
        print('Distance/mode:', [(x['sensors']['distance_cm'], x['mode'], x['watchdog_stops']) for x in readings])
    print({k:v for k,v in report.items() if k not in ('samples','usb','results')})
