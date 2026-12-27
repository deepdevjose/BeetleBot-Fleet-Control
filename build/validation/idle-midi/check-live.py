import asyncio,gzip,json,subprocess,time,sys
from pathlib import Path
sys.path.insert(0,str(Path('tools').resolve()))
from check_gateway_login import Client
from websockets.asyncio.client import connect
BASE='http://192.168.4.1';ROOT=Path('build/validation/idle-midi');report={'source':'physical BB-001 and S3 gateway','motor_commands_sent':0}
def cmd(*args):return subprocess.check_output(args,text=True,stderr=subprocess.STDOUT,timeout=25).strip()
class Control:
 def __init__(self):self.client=Client();self.sequence=0;self.pending={};self.fleet=None;self.pongs=0;self.offset=0;self.tasks=[]
 async def start(self):
  await asyncio.to_thread(self.client.request,'/api/session',{})
  me=(await asyncio.to_thread(self.client.request,'/api/me'))['body'];self.user=me['user'];self.offset=me['server_ms']-time.monotonic()*1000
  self.ws=await connect('ws://192.168.4.1/ws',origin=BASE,additional_headers={'Cookie':self.client.cookie()},proxy=None,ping_interval=None)
  await self.ws.send(json.dumps({'version':1,'action':'AUTH','ticket':me['ws_ticket']}))
  auth=json.loads(await self.ws.recv());assert auth['type']=='AUTH_OK'
  self.offset=auth['server_ms']-time.monotonic()*1000
  self.tasks=[asyncio.create_task(self.receive()),asyncio.create_task(self.heartbeat())]
 async def send(self,action,**extra):
  self.sequence+=1;n=self.sequence
  await self.ws.send(json.dumps({'version':1,'action':action,'sequence':n,'at_ms':round(time.monotonic()*1000+self.offset)&0xffffffff,**extra}));return n
 async def request(self,action,**extra):
  # No await between reserving sequence and installing future.
  n=self.sequence+1;future=asyncio.get_running_loop().create_future();self.pending[n]=future
  await self.send(action,**extra)
  try:return await asyncio.wait_for(future,4)
  finally:self.pending.pop(n,None)
 async def heartbeat(self):
  while True:await self.send('PING');await asyncio.sleep(.1)
 async def receive(self):
  async for packet in self.ws:
   d=json.loads(packet)
   if d['type']=='PONG':self.pongs+=1;self.offset=d['server_ms']-time.monotonic()*1000
   elif d['type']=='FLEET':self.fleet=d
   elif d['type']=='RESULT':
    future=self.pending.get(d['request'])
    if future and not future.done():future.set_result(d)
 def robot(self):return next((r for r in (self.fleet or {}).get('robots',[]) if r['id']=='BB-001'),None)
 async def wait(self,predicate,seconds=4):
  deadline=time.monotonic()+seconds
  while time.monotonic()<deadline:
   if predicate():return
   await asyncio.sleep(.05)
  raise AssertionError('Timed out awaiting robot state')
 async def effect(self,effect,value,confirmed,**extra):
  for attempt in range(4):
   result=await self.request('EFFECT',robot_id='BB-001',effect=effect,value=value,**extra)
   if result['result']=='ROUTING_FAILED':await asyncio.sleep(.1);continue
   assert result['result']=='ROUTED',result
   await self.wait(lambda:self.robot() and ((self.robot()['ack_sequence']-result['command_sequence'])&0xffffffff)<0x80000000 and confirmed(self.robot()))
   return
  raise AssertionError('Unable to route effect')
 async def close(self):
  for task in self.tasks:task.cancel()
  if self.tasks:await asyncio.gather(*self.tasks,return_exceptions=True)
  await self.ws.close()
async def test():
 first=Control();second=None
 try:
  await first.start();await first.wait(lambda:first.robot() and first.robot()['online'] and first.robot()['controllable'])
  r=first.robot();assert r['firmware']=='bfcs-1.3.0-midi';assert first.fleet['health']['firmware']=='gateway-1.4.0-midi'
  for path in ['app.js','midi.js','i18n.js']:
   with first.client.http.open(BASE+'/'+path,timeout=4) as response:
    data=response.read()
    if response.headers.get('Content-Encoding')=='gzip':data=gzip.decompress(data)
   assert data==Path('web',path).read_bytes()
  report['assets_verified']=True
  result=await first.request('CLAIM',robot_id='BB-001');assert result['result']=='OK',result
  song=json.loads((ROOT/'thriller-selected.json').read_text());notes=song['notes']
  await first.effect('MIDI_BEGIN',len(notes),lambda r:r['midi_count']==len(notes) and r['midi_received']==0)
  for offset in range(0,len(notes),16):
   chunk=notes[offset:offset+16];packed=''.join(f'{hz:04x}{ms:04x}' for hz,ms in chunk)
   await first.effect('MIDI_CHUNK',offset,lambda r,end=offset+len(chunk):r['midi_received']>=end,duration_ms=len(chunk),notes=packed)
  await first.effect('MIDI_PLAY',0,lambda r:r['midi_playing'])
  report['midi']={'file':'Michael Jackson - Thriller.mid','track':song['track'],'channel':song['channel'],'uploaded_events':len(notes),'play_acknowledged':True}
  # Stop the song after its first second; leave motors stationary for the timeout test.
  await asyncio.sleep(1)
  await first.effect('BEEP',0,lambda r:not r['midi_playing'])
  started=time.monotonic();before=first.pongs
  print('MIDI upload/play/stop confirmed. Waiting for real 60-second idle release with PINGs active.',flush=True)
  for step in range(7):
   await asyncio.sleep(9)
   if first.fleet.get('control_expired'):break
   assert first.robot()['owner']==first.user
   print(f'Idle check: {round(time.monotonic()-started)} seconds; robot still reserved.',flush=True)
  await first.wait(lambda:first.fleet.get('control_expired') and not first.robot()['owner'] and not first.robot()['stop_pending'],5)
  elapsed=time.monotonic()-started
  assert 59<=elapsed<=70,elapsed
  assert first.pongs-before>400
  assert not (await asyncio.to_thread(first.client.request,'/api/me'))['body']['authenticated']
  result=await first.request('CLAIM',robot_id='BB-001');assert result['result']=='SESSION_IDLE'
  report['idle_release']={'elapsed_observed_s':round(elapsed,2),'background_pongs':first.pongs-before,'session_invalidated':True,'stop_acknowledged':True,'expired_session_rejected':True}
  second=Control();await second.start()
  result=await second.request('CLAIM',robot_id='BB-001');assert result['result']=='OK',result
  report['second_device_claim_without_reload']=True
  result=await second.request('RELEASE',robot_id='BB-001');assert result['result']=='STOP_REQUESTED'
  report['pass']=True
 finally:
  for client in [second,first]:
   if client:
    try:await client.request('RELEASE',robot_id='BB-001')
    except Exception:pass
    await client.close()
iface='wlp0s20f3';profile='BFCS-idle-midi-'+str(int(time.time()));previous=cmd('nmcli','-g','GENERAL.CONNECTION','device','show',iface);created=False
try:
 cmd('nmcli','connection','add','type','wifi','ifname',iface,'con-name',profile,'ssid','BeetleBot-Fleet','connection.autoconnect','no','ipv4.method','auto','ipv6.method','disabled','802-11-wireless.bssid','AE:A7:04:E4:14:A8');created=True
 cmd('nmcli','connection','up','id',profile,'ifname',iface)
 asyncio.run(test())
except Exception as error:report.update({'pass':False,'error':repr(error)});raise
finally:
 try:
  if previous and previous!='--':cmd('nmcli','connection','up','id',previous,'ifname',iface);report['previous_network_restored']=True
 finally:
  if created:cmd('nmcli','connection','delete','id',profile)
  (ROOT/'live.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report),flush=True)
