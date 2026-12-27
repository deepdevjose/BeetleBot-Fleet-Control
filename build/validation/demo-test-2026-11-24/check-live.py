import asyncio,gzip,hashlib,importlib.util,json,subprocess,time
from pathlib import Path
from websockets.asyncio.client import connect
OUT=Path(__file__).parent
spec=importlib.util.spec_from_file_location('access',Path('tools/check_gateway_login.py'));access=importlib.util.module_from_spec(spec);spec.loader.exec_module(access)
report={'source':'physical ESP32-S3 gateway','nonzero_motor_commands_sent':0,'valid_trials_started':0};visitor=None;created=False

def nm(*args):return subprocess.check_output(['nmcli',*args],stderr=subprocess.STDOUT,text=True,timeout=35).strip()
async def rejected_actions(client):
    me=client.request('/api/me')['body'];clock=me['server_ms'];start=time.monotonic();seq=0;results=[]
    async with connect('ws://192.168.4.1/ws',origin=access.BASE,additional_headers={'Cookie':client.cookie()},proxy=None,ping_interval=None,open_timeout=5) as socket:
        await socket.send(json.dumps({'version':1,'action':'AUTH','ticket':me['ws_ticket']}))
        while True:
            d=json.loads(await asyncio.wait_for(socket.recv(),3))
            if d.get('type')=='AUTH_OK':clock=d['server_ms'];start=time.monotonic();break
        for action,fields in [('DEMO_TEST_START',{'robot_id':'BB-001','robot_mac':'02:00:00:00:00:01','step':'ANIMATIONS','motion':False}),('DEMO_START',{'motion':False}),('DEMO_STOP',{})]:
            seq+=1;await socket.send(json.dumps({'version':1,'sequence':seq,'at_ms':(clock+round((time.monotonic()-start)*1000))&0xffffffff,'action':'PING'}))
            seq+=1;await socket.send(json.dumps({'version':1,'sequence':seq,'at_ms':(clock+round((time.monotonic()-start)*1000))&0xffffffff,'action':action,**fields}))
            while True:
                d=json.loads(await asyncio.wait_for(socket.recv(),3))
                if d.get('type')=='RESULT' and d.get('request')==seq:results.append(d['result']);break
    return results
previous=nm('-g','GENERAL.CONNECTION','device','show','wlp0s20f3');profile='BFCS-Demo-test-verify'
try:
    nm('connection','add','type','wifi','ifname','wlp0s20f3','con-name',profile,'ssid','BeetleBot-Fleet','connection.autoconnect','no','ipv4.method','auto','ipv6.method','disabled','802-11-wireless.bssid','AE:A7:04:E4:14:A8');created=True
    nm('connection','up','id',profile,'ifname','wlp0s20f3')
    client=access.Client();data=client.request('/api/fleet')['body']
    assert data['health']['firmware']=='gateway-1.8.0-demo-test' and data['demo']['test_supported'] and not data['demo']['active']
    asset_spec=importlib.util.spec_from_file_location('assets','tools/build_assets.py');assets=importlib.util.module_from_spec(asset_spec);asset_spec.loader.exec_module(assets)
    hashes={}
    for name in ['index.html','app.js','style.css','i18n.js']:
        with client.http.open(access.BASE+'/'+name,timeout=7) as response:raw=response.read()
        if raw.startswith(b'\x1f\x8b'):raw=gzip.decompress(raw)
        assert raw==assets.asset_source(name),name+' differs from built source'
        hashes[name]=hashlib.sha256(raw).hexdigest()
    visitor=access.Client();assert visitor.request('/api/session',{})['status']==200
    results=asyncio.run(rejected_actions(visitor));assert results==['ADMIN_REQUIRED']*3
    after=client.request('/api/fleet')['body'];assert not after['demo']['active']
    report.update(passed=True,firmware=data['health']['firmware'],demo_test_supported=True,assets_match_prepared_source=hashes,operator_actions_rejected=results,robots=[{k:r[k] for k in ['id','mac','online','firmware','demo_version','movement']} for r in after['robots']],health=after['health'])
finally:
    if visitor:
        try:visitor.request('/api/logout',{})
        except Exception:pass
    if previous and previous not in ('--',profile):nm('connection','up','id',previous,'ifname','wlp0s20f3');report['previous_network_restored']=True
    if created:nm('connection','delete','id',profile)
    (OUT/'live.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({k:v for k,v in report.items() if k not in ('health','assets_match_prepared_source')},indent=2))
