import asyncio, gzip, hashlib, hmac, importlib.util, json, subprocess, time
from pathlib import Path
from websockets.asyncio.client import connect
base=Path('build/validation/demo-2026-11-21')
spec=importlib.util.spec_from_file_location('access','tools/check_gateway_login.py');module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
report={'source':'physical ESP32-S3 gateway','nonzero_motor_commands_sent':0,'checks':{}}
def cmd(*args):return subprocess.check_output(args,text=True,stderr=subprocess.STDOUT,timeout=25).strip()
async def test_socket(client,actions):
 me=client.request('/api/me')['body'];clock=me['server_ms'];at=time.monotonic();seq=0;results=[]
 async with connect('ws://192.168.4.1/ws',origin=module.BASE,additional_headers={'Cookie':client.cookie()},proxy=None,ping_interval=None,open_timeout=5) as ws:
  await ws.send(json.dumps({'version':1,'action':'AUTH','ticket':me['ws_ticket']}))
  while True:
   data=json.loads(await asyncio.wait_for(ws.recv(),3))
   if data.get('type')=='AUTH_OK':clock=data['server_ms'];at=time.monotonic();break
  for action,extra in actions:
   seq+=1;await ws.send(json.dumps({'version':1,'action':'PING','sequence':seq,'at_ms':(clock+round((time.monotonic()-at)*1000))&0xffffffff}))
   seq+=1;request=seq
   await ws.send(json.dumps({'version':1,'action':action,'sequence':seq,'at_ms':(clock+round((time.monotonic()-at)*1000))&0xffffffff,**extra}))
   while True:
    data=json.loads(await asyncio.wait_for(ws.recv(),3))
    if data.get('type')=='RESULT' and data.get('request')==request:results.append(data['result']);break
 return results
previous=cmd('nmcli','-g','GENERAL.CONNECTION','device','show','wlp0s20f3');profile='BFCS-Demo-live-check';created=False
clients=[]
try:
 cmd('nmcli','connection','add','type','wifi','ifname','wlp0s20f3','con-name',profile,'ssid','BeetleBot-Fleet','connection.autoconnect','no','ipv4.method','auto','ipv6.method','disabled','802-11-wireless.bssid','AE:A7:04:E4:14:A8');created=True
 cmd('nmcli','connection','up','id',profile,'ifname','wlp0s20f3')
 guest=module.Client();data=guest.request('/api/fleet')['body'];assert data['health']['firmware']=='gateway-1.6.0-demo' and not data['demo']['active']
 report['checks']['gateway_version']=data['health']['firmware'];report['robots_before']=data['robots']
 assert not all(r['online'] and r.get('demo_ready') for r in data['robots']), 'All robots ready: skip start-precondition rejection test'
 for name,marker in [('index.html',b'id="open-demo"'),('app.js',b'DEMO_START')]:
  with guest.http.open(module.BASE+'/'+name,timeout=8) as response:raw=response.read()
  if raw[:2]==b'\x1f\x8b':raw=gzip.decompress(raw)
  assert marker in raw;assert hashlib.sha256(raw).digest()==hashlib.sha256((Path('web')/name).read_bytes()).digest()
 report['checks']['deployed_assets_match_sources']=True
 visitor=module.Client();clients.append(visitor);assert visitor.request('/api/session',{})['status']==200
 result=asyncio.run(test_socket(visitor,[('DEMO_START',{'motion':False}),('DEMO_STOP',{})]));assert result==['ADMIN_REQUIRED','ADMIN_REQUIRED'];report['checks']['operator_rejected']=result
 config=json.loads(Path('config/local.json').read_text());account=next(a for a in config['accounts'] if a['name']=='admin');password='admin'+chr(32)+'123'
 derived=hashlib.pbkdf2_hmac('sha256',password.encode(),bytes.fromhex(account['salt']),config['kdf_iterations']).hex();assert hmac.compare_digest(derived,account['hash']),'Configured admin credential differs; live login skipped'
 admin=module.Client();clients.append(admin);assert admin.request('/api/login',{'username':'admin','password':password})['status']==200
 result=asyncio.run(test_socket(admin,[('DEMO_START',{'motion':True,'turn_ms':[0]*8}),('DEMO_START',{'motion':False}),('DEMO_STOP',{})]))
 assert result[0]=='DEMO_CALIBRATION_REQUIRED' and result[1] in ('DEMO_UPDATE_REQUIRED','DEMO_FOUR_ROBOTS_REQUIRED','DEMO_ROBOTS_BUSY') and result[2]=='STOP_REQUESTED'
 report['checks']['admin_preflight']=result
 after=guest.request('/api/fleet')['body'];assert not after['demo']['active'];report['robots_after']=after['robots'];report['checks']['demo_remained_idle']=True;report['pass']=True
finally:
 for client in clients:
  try:client.request('/api/logout',{})
  except Exception:pass
 if previous and previous not in ('--',profile):cmd('nmcli','connection','up','id',previous,'ifname','wlp0s20f3');report['previous_network_restored']=True
 if created:cmd('nmcli','connection','delete','id',profile)
 (base/'live.json').write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps({'pass':report.get('pass',False),'checks':report['checks'],'previous_network_restored':report.get('previous_network_restored',False)},indent=2))
