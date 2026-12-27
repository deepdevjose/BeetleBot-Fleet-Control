import subprocess,json,time
from pathlib import Path
s=json.loads(Path('build/validation/gateway-s3-wifi.json').read_text())
done=Path('build/validation/gateway-s3-network-done')
done.unlink(missing_ok=True)
try:
 subprocess.run(['nmcli','connection','up','id',s['profile'],'ifname','wlp0s20f3'],check=True,timeout=25)
 print('Gateway Wi-Fi connected for validation',flush=True)
 until=time.monotonic()+90
 while not done.exists() and time.monotonic()<until:time.sleep(.5)
finally:
 subprocess.run(['nmcli','connection','up','id',s['previous'],'ifname','wlp0s20f3'],check=True,timeout=25)
 subprocess.run(['nmcli','connection','delete','id',s['profile']],check=True,timeout=10)
 print('Previous Wi-Fi restored and temporary profile deleted',flush=True)
