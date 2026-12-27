import subprocess,json,time
from pathlib import Path
from urllib.request import build_opener,ProxyHandler
root=Path.cwd();iface='wlp0s20f3';cli='/home/deepdevjose/.npm/_npx/31e32ef8478fbf80/node_modules/.bin/playwright-cli'
def cmd(args,timeout=25):
 p=subprocess.run(args,capture_output=True,text=True,timeout=timeout)
 if p.returncode:
  Path('build/validation/gateway-s3-command-error.log').write_text(p.stdout+p.stderr)
  print(p.stdout+p.stderr,flush=True)
  p.check_returncode()
 return p.stdout
previous=cmd(['nmcli','-g','GENERAL.CONNECTION','device','show',iface]).strip()
profile='BFCS-S3-live-'+str(int(time.time()))
report={}
try:
 cmd(['nmcli','connection','add','type','wifi','ifname',iface,'con-name',profile,'ssid','BeetleBot-Fleet','connection.autoconnect','no','ipv4.method','auto','ipv6.method','disabled','802-11-wireless.bssid','AE:A7:04:E4:14:A8'])
 cmd(['nmcli','connection','up','id',profile,'ifname',iface])
 http=build_opener(ProxyHandler({}))
 with http.open('http://192.168.4.1/api/fleet',timeout=5) as r:report['fleet']=json.load(r)
 print('Online robots '+str([(r['id'],r['online']) for r in report['fleet']['robots']]),flush=True)
 p=subprocess.run(['python3','tools/check_gateway_login.py','--showcase','--output','build/validation/gateway-s3-access-live.json'],capture_output=True,text=True,timeout=35)
 Path('build/validation/gateway-s3-access-live.log').write_text(p.stdout+p.stderr)
 report['access_returncode']=p.returncode
 result=cmd([cli,'-s=bfcs-s3','goto','http://192.168.4.1/'],20)
 Path('build/validation/gateway-s3-browser-live.log').write_text(result)
 print(result,flush=True)
 print(cmd([cli,'-s=bfcs-s3','snapshot'],10),flush=True)
 if report['fleet']['robots'][0]['controllable']:
  result=cmd([cli,'-s=bfcs-s3','run-code','--filename','build/validation/gateway-s3-ownership-browser.cjs'],60)
  Path('build/validation/gateway-s3-ownership-live.log').write_text(result)
  print(result,flush=True)
  report['ownership_browser_passed']='### Error' not in result and 'exclusiveBetweenBrowsers' in result
 else:
  report['physical_ownership_cycles']='pending BB-001 power/connection'
  print('BB-001 offline, physical ownership cycles pending',flush=True)
 print(cmd([cli,'-s=bfcs-s3','eval',"JSON.stringify({cards:document.querySelectorAll('.fleet-card').length,loaderHidden:document.querySelector('#startup-loader').hidden,driveDisabled:document.querySelector('#navigate-control').disabled,user,role,revision:ownershipRevision})"],10),flush=True)
 print(cmd([cli,'-s=bfcs-s3','screenshot','--filename=output/playwright/gateway-s3-live.png'],10),flush=True)
 report['browser_loaded']=True
finally:
 cmd(['nmcli','connection','up','id',previous,'ifname',iface])
 cmd(['nmcli','connection','delete','id',profile])
 report['previous_network_restored']=True
 Path('build/validation/gateway-s3-live-batch.json').write_text(json.dumps(report,indent=2))
 print('Previous Wi-Fi restored',flush=True)
