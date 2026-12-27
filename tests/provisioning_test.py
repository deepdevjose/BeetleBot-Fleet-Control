#!/usr/bin/env python3
import contextlib,hashlib,importlib.util,io,json,sys,tempfile
from pathlib import Path
spec=importlib.util.spec_from_file_location('provision',Path('tools/provision.py'));m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
with tempfile.TemporaryDirectory(prefix='bfcs-provision-') as folder:
    m.LOCAL=Path(folder)/'local.json';m.HEADER=Path(folder)/'ProvisionedConfig.h'
    salt='11'*16;password='admin'+chr(32)+'123'
    config=dict(ssid='Test-Fleet',wifi_password='test-network-only',channel=6,
        accounts=[dict(name='admin',salt=salt,hash=hashlib.pbkdf2_hmac('sha256',password.encode(),bytes.fromhex(salt),120000).hex())]+[dict(name=f'operator{i:02d}',salt=salt,hash='22'*32) for i in range(1,5)],
        operator_initial_passwords={'operator01':'legacy-test-password'},robots=[dict(id=f'BB-{i:03d}',profile='KS5002-v1' if i==1 else 'KE3059-v1',mac='',key=f'{i:02x}'*32) for i in range(1,5)])
    original=json.loads(json.dumps(config));m.LOCAL.write_text(json.dumps(config));sys.argv=['provision','migrate-access','--showcase']
    with contextlib.redirect_stdout(io.StringIO()):m.main()
    migrated=json.loads(m.LOCAL.read_text())
    assert migrated['robots']==original['robots'] and migrated['wifi_password']==original['wifi_password']
    assert migrated['kdf_iterations']==1000 and 'operator_initial_passwords' not in migrated
    assert len(migrated['accounts'])==1
    assert 'operator01' not in m.HEADER.read_text()
    admin=migrated['accounts'][0]
    assert hashlib.pbkdf2_hmac('sha256',password.encode(),bytes.fromhex(admin['salt']),1000).hex()==admin['hash']
    assert m.LOCAL.stat().st_mode&0o777==0o600 and m.HEADER.stat().st_mode&0o777==0o600
    assert 'OpenAccessPoint = false;' in m.HEADER.read_text()
    opened=dict(migrated,wifi_security='open',wifi_password='')
    m.emit(opened)
    assert 'OpenAccessPoint = true;' in m.HEADER.read_text() and 'WifiPassword[] = "";' in m.HEADER.read_text()
    # A contradictory mode/password must not silently produce a different network.
    for mode,password in [('open','still-a-password'),('wpa2',''),('wpa2','short'),('typo','')]:
        try:m.emit(dict(migrated,wifi_security=mode,wifi_password=password))
        except ValueError:pass
        else:raise AssertionError('Invalid Wi-Fi configuration accepted')
    m.LOCAL.unlink();sys.argv=['provision','init','--showcase']
    with contextlib.redirect_stdout(io.StringIO()):m.main()
    fresh=json.loads(m.LOCAL.read_text())
    assert fresh['wifi_security']=='open' and fresh['wifi_password']==''
    assert len(fresh['robots'])==4 and fresh['accounts'][0]['hash']
print('Provisioning: legacy migration preserves robot/network keys; new installs use open AP; contradictory Wi-Fi settings rejected; admin hash and private file permissions retained')
