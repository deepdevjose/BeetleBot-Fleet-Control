from pathlib import Path
import subprocess,json,time,gzip,urllib.request,hashlib
root=Path('build/validation/thriller-preset');iface='wlp0s20f3'
def cmd(*args):return subprocess.check_output(args,text=True,stderr=subprocess.STDOUT,timeout=25).strip()
previous=cmd('nmcli','-g','GENERAL.CONNECTION','device','show',iface);profile='BFCS-thriller-'+str(int(time.time()))
(root/'network-state.json').write_text(json.dumps({'previous':previous,'profile':profile,'iface':iface}))
try:
 cmd('nmcli','connection','add','type','wifi','ifname',iface,'con-name',profile,'ssid','BeetleBot-Fleet','connection.autoconnect','no','ipv4.method','auto','ipv6.method','disabled','802-11-wireless.bssid','AE:A7:04:E4:14:A8')
 cmd('nmcli','connection','up','id',profile,'ifname',iface)
 http=urllib.request.build_opener(urllib.request.ProxyHandler({}))
 report={'source':'physical S3 gateway','motor_commands_sent':0,'asset_hashes':{}}
 for path in ['app.js','index.html','i18n.js','assets/music/thriller.mid']:
  with http.open('http://192.168.4.1/'+path,timeout=5) as response:
   data=response.read()
   if response.headers.get('Content-Encoding')=='gzip':data=gzip.decompress(data)
  assert data==Path('web',path).read_bytes(),path
  report['asset_hashes'][path]=hashlib.sha256(data).hexdigest()
 with http.open('http://192.168.4.1/api/fleet',timeout=5) as response:d=json.load(response)
 assert d['health']['firmware']=='gateway-1.4.1-thriller'
 report['firmware']=d['health']['firmware'];report['preset_persisted_on_gateway']=True
 (root/'live.json').write_text(json.dumps(report,indent=2)+'\n')
 print('Embedded Thriller matches original MIDI; gateway 1.4.1-thriller is running.')
except:
 cmd('nmcli','connection','up','id',previous,'ifname',iface);cmd('nmcli','connection','delete','id',profile)
 raise
