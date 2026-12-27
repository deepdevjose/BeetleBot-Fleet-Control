from pathlib import Path
import gzip,hashlib,json,subprocess,time,urllib.request
iface='wlp0s20f3';profile='BFCS-visitors-verify-'+str(int(time.time()));report={'source':'real ESP32 automatic visitor UI','motor_commands_sent':0,'association_password_supplied':False}
def cmd(*args):return subprocess.check_output(args,text=True,stderr=subprocess.STDOUT,timeout=25).strip()
previous=cmd('nmcli','-g','GENERAL.CONNECTION','device','show',iface);created=False
try:
 cmd('nmcli','connection','add','type','wifi','ifname',iface,'con-name',profile,'ssid','BeetleBot-Fleet','connection.autoconnect','no','ipv4.method','auto','ipv6.method','disabled','802-11-wireless.bssid','48:E7:29:99:50:39');created=True
 cmd('nmcli','connection','up','id',profile,'ifname',iface);report['open_association']=True
 http=urllib.request.build_opener(urllib.request.ProxyHandler({}));assets={}
 for route,path in [('/','web/index.html'),('/style.css','web/style.css'),('/app.js','web/app.js'),('/i18n.js','web/i18n.js'),('/assets/xjtlu-navy.webp','web/assets/xjtlu-navy.webp'),('/assets/xjtlu-white.webp','web/assets/xjtlu-white.webp'),('/assets/beetlebot.webp','web/assets/beetlebot.webp'),('/assets/control-qr.svg','web/assets/control-qr.svg')]:
  with http.open('http://192.168.4.1'+route,timeout=8) as response:
   data=response.read();encoding=response.headers.get('Content-Encoding')
  if encoding=='gzip':data=gzip.decompress(data)
  assert data==Path(path).read_bytes(),route
  assets[route]={'identical_to_source':True,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()}
 report['assets']=assets
 with http.open('http://192.168.4.1/api/fleet',timeout=8) as response:fleet=json.load(response)
 assert len(fleet['robots'])==4 and all('sensors' in r and 'modes' in r and 'effects' in r for r in fleet['robots'])
 report['configured_robots']=len(fleet['robots']);report['online_robots']=sum(r['online'] for r in fleet['robots'])
 cli='/home/deepdevjose/.npm/_npx/31e32ef8478fbf80/node_modules/@playwright/cli/playwright-cli.js'
 p=subprocess.run(['node',cli,'-s=visitors','run-code',Path('build/validation/visitors-live-browser.cjs').read_text()],text=True,capture_output=True,timeout=55)
 Path('build/validation/visitors-browser-final-live.log').write_text(p.stdout+p.stderr)
 assert '"languageThemeViewportCombinations":12' in p.stdout and '### Error' not in p.stdout,'Live browser failed: '+p.stdout[:1100]
 report['browser_pass']=True
 p=subprocess.run(['python3','tools/check_gateway_login.py','--showcase','--output','build/validation/visitors-access-final-live.json'],text=True,capture_output=True,timeout=50)
 report['access_suite_pass']=p.returncode==0
 assert p.returncode==0,'Access verification failed: '+p.stdout[-1000:]
 report['pass']=True
except Exception as error:report.update({'pass':False,'error':str(error)})
finally:
 if previous and previous not in ('--',profile):
  try:cmd('nmcli','connection','up','id',previous,'ifname',iface);report['previous_network_restored']=True
  except Exception as error:report['restore_error']=str(error)
 if created:
  try:cmd('nmcli','connection','delete','id',profile)
  except Exception as error:report['cleanup_error']=str(error)
 Path('build/validation/visitors-network-final-live.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
