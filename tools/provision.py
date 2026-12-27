#!/usr/bin/env python3
"""Create private BFCS configuration; no secrets printed or committed."""
import argparse, getpass, hashlib, json, os, secrets
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
LOCAL = ROOT / 'config/local.json'
HEADER = ROOT / 'src/fleet/ProvisionedConfig.h'
ITERATIONS = 1_000
LEGACY_ITERATIONS = 120_000

def record(password):
    salt = secrets.token_hex(16)
    return dict(salt=salt, hash=hashlib.pbkdf2_hmac('sha256', password.encode(), bytes.fromhex(salt), ITERATIONS).hex())

def emit(c):
    # Validate all text before writing C++ literals. JSON quoting is also valid for these ASCII fields.
    # Legacy configurations retain their explicit password until deliberately changed.
    security = c.get('wifi_security', 'wpa2' if c['wifi_password'] else 'open')
    if security not in ('open', 'wpa2'): raise ValueError('Invalid Wi-Fi security mode')
    if not 1 <= c['channel'] <= 11 or (security == 'open' and c['wifi_password']) or (security == 'wpa2' and not 8 <= len(c['wifi_password']) <= 63):
        raise ValueError('Invalid Wi-Fi channel or password')
    if len(c['ssid']) > 32 or not c['ssid'].isascii(): raise ValueError('Invalid SSID')
    if c.get('kdf_iterations') != ITERATIONS: raise ValueError('Run migrate-access first to derive the fast administrator hash')
    lines = ['#pragma once', '// PRIVATE generated file. Do not publish.', '#include <stdint.h>', 'namespace provision {',
             f'constexpr char SSID[] = {json.dumps(c["ssid"])};',
             f'constexpr bool OpenAccessPoint = {str(security == "open").lower()};',
             f'constexpr char WifiPassword[] = {json.dumps(c["wifi_password"])};',
             f'constexpr uint8_t Channel = {c["channel"]};', f'constexpr uint32_t KdfIterations = {ITERATIONS};',
             'struct Account { const char* name; const char* salt; const char* hash; };', 'constexpr Account Accounts[1] = {']
    admins = [account for account in c['accounts'] if account['name']=='admin']
    if len(admins) != 1: raise ValueError('Exactly one admin account is required')
    for u in admins:
        if u['name']=='admin' and (len(u['salt']) != 32 or len(u['hash']) != 64): raise ValueError('Bad admin credential record')
        lines.append('  {' + ','.join(json.dumps(u[k]) for k in ('name','salt','hash')) + '},')
    lines += ['};', 'struct RobotProfile { const char* key; const char* profile; const char* mac; };', 'constexpr RobotProfile Robots[4] = {']
    for r in c['robots']:
        if r['profile'] not in ('KS5002-v1','KE3059-v1'): raise ValueError('Unsupported hardware profile')
        if len(r['key']) != 64: raise ValueError('Bad robot key')
        bytes.fromhex(r['key'])
        if r['mac'] and (len(r['mac']) != 17 or len(bytes.fromhex(r['mac'].replace(':',''))) != 6): raise ValueError('Bad MAC')
        lines.append('  {' + ','.join(json.dumps(r[k]) for k in ('key','profile','mac')) + '},')
    lines += ['};', '}']
    private_write(HEADER, '\n'.join(lines)+'\n')

def private_write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    os.fchmod(fd, 0o600)
    with os.fdopen(fd, 'w') as f: f.write(text)

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('action', choices=['init','emit','password','migrate-access'])
    ap.add_argument('--showcase', action='store_true', help='Use the requested development admin password')
    ap.add_argument('--user', choices=['admin'])
    args = ap.parse_args()
    if args.action == 'init':
        if LOCAL.exists(): ap.error('Configuration exists; edit it and run emit. Never rotate robot keys accidentally.')
        admin_password = ('admin' + chr(32) + '123') if args.showcase else getpass.getpass('Admin password (12+ characters): ')
        if not args.showcase and len(admin_password) < 12: ap.error('Use at least 12 characters')
        accounts = [dict(name='admin', **record(admin_password))]
        c = dict(ssid='BeetleBot-Fleet', wifi_security='open', wifi_password='', channel=6,
                 accounts=accounts, kdf_iterations=ITERATIONS,
                 robots=[dict(id=f'BB-{i:03d}', profile='KS5002-v1' if i==1 else 'KE3059-v1',
                              mac='', key=secrets.token_hex(32)) for i in range(1,5)])
        private_write(LOCAL,json.dumps(c,indent=2)+'\n')
    else:
        c = json.loads(LOCAL.read_text())
        if args.action == 'password':
            if args.user != 'admin': ap.error('Only admin has a password; visitors use automatic browser sessions')
            p = getpass.getpass('New password (12+ characters): ')
            if not 12 <= len(p) <= 64: ap.error('Use 12..64 characters')
            next(u for u in c['accounts'] if u['name']==args.user).update(record(p))
            c['kdf_iterations']=ITERATIONS
            c.get('operator_initial_passwords',{}).pop(args.user,None)
            private_write(LOCAL,json.dumps(c,indent=2)+'\n')
    if args.action == 'migrate-access':
        old = c['accounts'][0]
        password = ('admin' + chr(32) + '123') if args.showcase else getpass.getpass('Current administrator password: ')
        actual = hashlib.pbkdf2_hmac('sha256',password.encode(),bytes.fromhex(old['salt']),c.get('kdf_iterations',LEGACY_ITERATIONS)).hex()
        if not secrets.compare_digest(actual,old['hash']): ap.error('Current admin password did not match; configuration was not modified')
        old.update(record(password))
        c['accounts'] = [old]
        c.pop('operator_initial_passwords',None)
        c['kdf_iterations']=ITERATIONS
        private_write(LOCAL,json.dumps(c,indent=2)+'\n')
    emit(c)
    print('Private configuration and firmware header ready. Credentials are in config/local.json (mode 600).')
if __name__ == '__main__': main()
