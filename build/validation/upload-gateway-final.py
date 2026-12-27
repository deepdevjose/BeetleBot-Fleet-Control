from pathlib import Path
import subprocess
identity=subprocess.run(['/home/deepdevjose/.arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool','--port','/dev/ttyUSB0','read-mac'],capture_output=True,text=True)
Path('build/validation/visitors-identity.log').write_text(identity.stdout+identity.stderr)
assert identity.returncode==0 and '48:e7:29:99:50:38' in identity.stdout.lower(),'Gateway identity mismatch'
with Path('build/validation/visitors-upload.log').open('w') as log:
    result=subprocess.run(['arduino-cli','upload','--fqbn','esp32:esp32:esp32','--port','/dev/ttyUSB0','--input-dir','build/gateway','--verify','gateway/BFCS_Gateway'],stdout=log,stderr=subprocess.STDOUT)
assert result.returncode==0,'Upload failed'
print('Gateway identity matched and firmware upload verified')
