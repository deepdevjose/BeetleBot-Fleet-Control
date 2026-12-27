from pathlib import Path
import json,subprocess,time,urllib.request
iface='wlp0s20f3';profile='BFCS-BB001-diagnose-'+str(int(time.time()))
def cmd(*args):return subprocess.check_output(args,text=True,stderr=subprocess.STDOUT,timeout=25).strip()
previous=cmd('nmcli','-g','GENERAL.CONNECTION','device','show',iface);created=False
report={'motor_commands_sent':0,'mac':'c0:cd:d6:cb:fc:cc'}
try:
    cmd('nmcli','connection','add','type','wifi','ifname',iface,'con-name',profile,'ssid','BeetleBot-Fleet','connection.autoconnect','no','ipv4.method','auto','ipv6.method','disabled','802-11-wireless.bssid','48:E7:29:99:50:39');created=True
    cmd('nmcli','connection','up','id',profile,'ifname',iface)
    http=urllib.request.build_opener(urllib.request.ProxyHandler({}))
    for attempt in range(4):
        with http.open('http://192.168.4.1/api/fleet',timeout=8) as response:data=json.load(response)
        robot=next(item for item in data['robots'] if item['id']=='BB-001')
        if robot['online']:break
        time.sleep(2)
    samples=[]
    for _ in range(12):
        with http.open('http://192.168.4.1/api/fleet',timeout=8) as response:sample=json.load(response)
        r=next(item for item in sample['robots'] if item['id']=='BB-001')
        samples.append({key:r.get(key) for key in ('online','owner','locked','mode','movement','age_ms','sensors','watchdog_stops','ack_sequence','ack_rtt_ms')})
        time.sleep(.25)
    report['samples']=samples
    report.update(robot=robot,stations=data['health']['stations'],registration_verified=robot['online'] and robot['profile']=='KS5002-v1' and robot['firmware'].startswith('bfcs-1.2.'))
finally:
    if previous and previous not in ('--',profile):
        cmd('nmcli','connection','up','id',previous,'ifname',iface);report['previous_network_restored']=True
    if created:cmd('nmcli','connection','delete','id',profile)
    Path('build/validation/BB-001-sensors-diagnostic.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))
