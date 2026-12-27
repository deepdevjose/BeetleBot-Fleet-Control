from pathlib import Path
import subprocess,json
expected='ac:a7:04:e4:14:a8'
fqbn='esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi'
identity=subprocess.run(['/home/deepdevjose/.arduino15/packages/esp32/tools/esptool_py/5.3.1/esptool','--port','/dev/ttyACM0','read-mac'],capture_output=True,text=True,timeout=30)
Path('build/validation/thriller-preset/gateway-identity.log').write_text(identity.stdout+identity.stderr)
assert identity.returncode==0 and expected in identity.stdout.lower() and 'ESP32-S3' in identity.stdout,'Gateway identity mismatch'
options=json.loads(Path('build/gateway/build.options.json').read_text())
assert 'esp32s3' in options['fqbn'] and 'PSRAM=opi' in options['fqbn'],'Gateway build target mismatch'
with Path('build/validation/thriller-preset/gateway-upload.log').open('w') as log:
 result=subprocess.run(['arduino-cli','upload','--fqbn',fqbn,'--port','/dev/ttyACM0','--input-dir','build/gateway','--verify','gateway/BFCS_Gateway'],stdout=log,stderr=subprocess.STDOUT,timeout=120)
assert result.returncode==0,'Gateway upload failed'
print('Gateway S3 upload verified, MAC '+expected)
