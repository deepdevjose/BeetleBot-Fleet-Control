from pathlib import Path
import gzip,json,subprocess,time,urllib.request
base='http://192.168.4.1';iface='wlp0s20f3';profile='BFCS-home-check-'+str(int(time.time()))
report={'source':'physical BB-001 and ESP32-S3 gateway','motor_commands_sent':0,'samples':[]}
def cmd(*args):return subprocess.check_output(args,text=True,stderr=subprocess.STDOUT,timeout=25).strip()
http=urllib.request.build_opener(urllib.request.ProxyHandler({}))
def fleet():
 with http.open(base+'/api/fleet',timeout=3) as response:return json.load(response)
def sample(stage):
 d=fleet();r=next(r for r in d['robots'] if r['id']=='BB-001')
 s={'stage':stage,'server_ms':d['server_ms'],'online':r['online'],'firmware':r['firmware'],'movement':r['movement'],'sensors':r['sensors']}
 report['samples'].append(s)
 if r['sensors'].get('servo_settled') is False:assert r['sensors']['distance_cm'] is None,'Moving-head range was published'
 return r
def position(angle):
 return cmd('python3','build/validation/servo-command.py','SERVO POS '+str(angle),'.15')
prior=cmd('nmcli','-g','GENERAL.CONNECTION','device','show',iface);created=False
try:
 cmd('nmcli','connection','add','type','wifi','ifname',iface,'con-name',profile,'ssid','BeetleBot-Fleet','connection.autoconnect','no','ipv4.method','auto','ipv6.method','disabled','802-11-wireless.bssid','AE:A7:04:E4:14:A8');created=True
 cmd('nmcli','connection','up','id',profile,'ifname',iface)
 d=fleet();assert d['health']['firmware']=='gateway-1.3.2-home'
 r=sample('center_before');assert r['online'] and r['firmware']=='bfcs-1.2.8-home'
 with http.open(base+'/app.js',timeout=3) as response:
  raw=response.read()
  if response.headers.get('Content-Encoding')=='gzip':raw=gzip.decompress(raw)
 assert raw==Path('web/app.js').read_bytes(),'Gateway UI assets do not match'
 report['gateway_assets_verified']=True
 for angle,stage in [(-30,'left'),(0,'return_from_left'),(30,'right'),(0,'return_from_right')]:
  position(angle)
  until=time.monotonic()+2.1
  while time.monotonic()<until:
   sample(stage);time.sleep(.12)
 r=sample('center_final')
 assert r['sensors']['servo_settled'] and r['sensors']['servo_deg']==0 and r['movement']=='STOP'
 assert any(s['sensors'].get('servo_settled') is False for s in report['samples'])
 assert any(s['sensors']['servo_deg']==-30 for s in report['samples'])
 assert any(s['sensors']['servo_deg']==30 for s in report['samples'])
 report['pass']=True
except Exception as error:
 report['pass']=False;report['error']=repr(error)
finally:
 try:position(0)
 except Exception as error:report['center_cleanup_error']=repr(error)
 if prior and prior!='--':
  try:cmd('nmcli','connection','up','id',prior,'ifname',iface);report['previous_network_restored']=True
  except Exception as error:report['network_restore_error']=repr(error)
 if created:
  try:cmd('nmcli','connection','delete','id',profile)
  except Exception as error:report['profile_cleanup_error']=repr(error)
 Path('build/validation/servo-home-live.json').write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps({key:value for key,value in report.items() if key!='samples'}))
 print('Samples:',len(report['samples']))
raise SystemExit(0 if report.get('pass') else 1)
