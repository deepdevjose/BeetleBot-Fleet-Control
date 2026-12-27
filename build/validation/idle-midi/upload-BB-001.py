from pathlib import Path
import subprocess,json,hashlib
expected='c0:cd:d6:cb:fc:cc'
identity=subprocess.run(['/home/deepdevjose/.arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool','--port','/dev/ttyUSB0','read-mac'],capture_output=True,text=True,timeout=30)
Path('build/validation/idle-midi/BB-001-identity.log').write_text(identity.stdout+identity.stderr)
assert identity.returncode==0 and expected in identity.stdout.lower(),'Robot identity mismatch'
options=json.loads(Path('build/BB-001/build.options.json').read_text())
assert '-DROBOT_ID=1' in options['customBuildProperties'] and '-DBFCS_ENABLE_WIFI=1' in options['customBuildProperties']
with Path('build/validation/idle-midi/BB-001-upload.log').open('w') as log:
 result=subprocess.run(['arduino-cli','upload','--fqbn','esp32:esp32:esp32','--port','/dev/ttyUSB0','--input-dir','build/BB-001','--verify','.'],stdout=log,stderr=subprocess.STDOUT,timeout=90)
assert result.returncode==0,'Robot upload failed'
print('BB-001 upload verified, MAC '+expected)
