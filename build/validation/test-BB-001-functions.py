from pathlib import Path
import asyncio,json,subprocess,sys,time,urllib.request
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from tools.check_gateway_login import Client
iface='wlp0s20f3';profile='BFCS-BB001-functions-'+str(int(time.time()))
def cmd(*args):return subprocess.check_output(args,text=True,stderr=subprocess.STDOUT,timeout=25).strip()
report={'motor_test_requested':True,'wheels_raised_confirmed_by_user':True,'samples':[],'results':[]}
async def test():
    from websockets.asyncio.client import connect
    client=Client();claimed=False;lease=False;sequence=0;pending={};pings={};stage='CONNECT';started=time.monotonic();tasks=[]
    await asyncio.to_thread(client.request,'/api/session',{})
    me=(await asyncio.to_thread(client.request,'/api/me'))['body'];offset=me['server_ms']-time.monotonic()*1000
    async with connect('ws://192.168.4.1/ws',origin='http://192.168.4.1',additional_headers={'Cookie':client.cookie()},proxy=None,ping_interval=None) as socket:
        await socket.send(json.dumps({'version':1,'action':'AUTH','ticket':me['ws_ticket']}))
        auth=json.loads(await asyncio.wait_for(socket.recv(),3))
        assert auth.get('type')=='AUTH_OK'
        offset=auth['server_ms']-time.monotonic()*1000
        async def send(action,**values):
            nonlocal sequence
            sequence+=1;n=sequence
            if action=='PING':pings[n]=time.monotonic()*1000
            await socket.send(json.dumps({'version':1,'sequence':n,'at_ms':round(time.monotonic()*1000+offset)&0xffffffff,'action':action,**values}))
            return n
        async def request(action,**values):
            # No await occurs before registering the response future.
            n=sequence+1;future=asyncio.get_running_loop().create_future();pending[n]=future
            await send(action,**values)
            result=await asyncio.wait_for(future,3);report['results'].append({'stage':stage,'action':action,'result':result})
            assert result in ('OK','ROUTED','STOP_REQUESTED'),result
        async def receive():
            nonlocal offset
            async for raw in socket:
                d=json.loads(raw)
                if d.get('type')=='PONG':
                    now=time.monotonic()*1000;sent=pings.pop(d.get('request'),now)
                    offset=d['server_ms']+(now-sent)/2-now
                if d.get('type')=='RESULT':
                    future=pending.pop(d.get('request'),None)
                    if future and not future.done():future.set_result(d['result'])
                    elif d['result'] not in ('OK','ROUTED','STOP_REQUESTED'):report.setdefault('unsolicited_results',[]).append(d['result'])
                if d.get('type')=='FLEET':
                    r=next(r for r in d['robots'] if r['id']=='BB-001')
                    report['samples'].append({'stage':stage,'elapsed_ms':round((time.monotonic()-started)*1000),**{key:r[key] for key in ('mode','movement','sensors','watchdog_stops','ack_sequence')}})
        async def heartbeat():
            while True:
                await send('PING')
                if lease:await send('LEASE',robot_id='BB-001')
                await asyncio.sleep(.1)
        tasks=[asyncio.create_task(receive()),asyncio.create_task(heartbeat())]
        try:
            await request('CLAIM',robot_id='BB-001');claimed=True
            for angle,seconds in [(0,1.0),(25,1.3),(-25,1.5),(0,1.0)]:
                stage='SERVO_'+str(angle);await request('EFFECT',robot_id='BB-001',effect='SERVO',value=angle,duration_ms=200);await asyncio.sleep(seconds)
            for mode,seconds in [('LIGHT',4),('LINE',8)]:
                stage=mode;await request('MODE',robot_id='BB-001',mode=mode,speed=100,threshold=3000);lease=True;await asyncio.sleep(seconds)
                lease=False;await request('STOP',robot_id='BB-001');await asyncio.sleep(.5)
            report['commands_completed']=True
        finally:
            lease=False
            if claimed:
                try:await request('STOP',robot_id='BB-001');await request('RELEASE',robot_id='BB-001')
                except Exception as error:report['cleanup_error']=str(error)
            for task in tasks:task.cancel()
            await asyncio.gather(*tasks,return_exceptions=True)
    await asyncio.to_thread(client.request,'/api/logout',{})
previous=cmd('nmcli','-g','GENERAL.CONNECTION','device','show',iface);created=False
try:
    cmd('nmcli','connection','add','type','wifi','ifname',iface,'con-name',profile,'ssid','BeetleBot-Fleet','connection.autoconnect','no','ipv4.method','auto','ipv6.method','disabled','802-11-wireless.bssid','48:E7:29:99:50:39');created=True
    cmd('nmcli','connection','up','id',profile,'ifname',iface)
    asyncio.run(test())
except Exception as error:report['error']=str(error)
finally:
    if previous and previous not in ('--',profile):cmd('nmcli','connection','up','id',previous,'ifname',iface);report['previous_network_restored']=True
    if created:cmd('nmcli','connection','delete','id',profile)
    Path('build/validation/BB-001-functions-real.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
