#!/usr/bin/env python3
"""Loopback-only UI fixture. ALL robot states/metrics are SYNTHETIC, not firmware tests."""
import os, base64, hashlib, json, mimetypes, secrets, select, socket, struct, threading, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
IDLE_MS=int(os.environ.get('BFCS_TEST_IDLE_MS','60000'))
START=time.monotonic(); LOCK=threading.RLock(); SESSIONS={}; ROBOTS=[dict(id=f'BB-{i:03d}',owner='',locked=False,movement='STOP',routine=0,mode='MANUAL',assigned_at_ms=0,modes=9,effects=65535,midi_received=0,midi_count=0,midi_playing=False,sensors=dict(ready=True,distance_cm=32,line_left=True,line_right=False,light_left=3400,light_right=2900,servo_deg=0),ir_code=0) for i in range(1,5)]
SINGLE_ROBOT=int(os.environ.get('BFCS_TEST_SINGLE_ROBOT','0'))

DEMO=dict(active=False,motion=False,test_supported=True,test=False,robot_id='',step='',phase="Lista",progress=0,result="OK",duration_ms=60000,started=0)
TEST_STEPS={'REVERSE','PARTNERS','PARTNER_HELLO','FRONT','AUDIENCE_HELLO','SOLO','HOME','ANIMATIONS','SEQUENCE','LEFT_45','RIGHT_45','LEFT_90','RIGHT_90'}

def now(): return int((time.monotonic()-START)*1000)&0xffffffff
def frame(data):
    raw=json.dumps(data).encode() if not isinstance(data,bytes) else data
    return bytes([0x81,len(raw)])+raw if len(raw)<126 else b'\x81\x7e'+struct.pack('!H',len(raw))+raw
class Handler(BaseHTTPRequestHandler):
    protocol_version='HTTP/1.1'
    def log_message(self,*args): pass
    def session(self):
        cookie=self.headers.get('Cookie',''); token=next((p.strip()[5:] for p in cookie.split(';') if p.strip().startswith('bfcs=')),None)
        session=SESSIONS.get(token)
        return session if session and not session.get('revoked') and not session.get('idle_expired') else None
    def respond(self,status,data,content='application/json',cookie=None):
        raw=json.dumps(data).encode() if content=='application/json' else data
        self.send_response(status);self.send_header('Content-Type',content);self.send_header('Content-Length',str(len(raw)));self.send_header('Cache-Control','no-store')
        self.send_header('Content-Security-Policy',"default-src 'self'; connect-src 'self'; script-src 'self'; style-src 'self'; img-src 'self' data:; frame-ancestors 'none'; base-uri 'none'; form-action 'self'")
        if cookie:self.send_header('Set-Cookie',cookie)
        self.end_headers();self.wfile.write(raw)
    def do_POST(self):
        try:d=json.loads(self.rfile.read(min(int(self.headers.get('Content-Length','0')),512)))
        except Exception:self.respond(400,dict(result='INVALID_JSON'));return
        current=self.session()
        if self.path=='/api/logout':
            if current:
                current['revoked']=True
                with LOCK:
                    for robot in ROBOTS:
                        if robot['owner']==current['user']:robot.update(owner='',locked=False,movement='STOP',routine=0,mode='MANUAL')
            self.respond(200,dict(result='OK'),cookie='bfcs=; Path=/; Max-Age=0');return
        if self.path in ('/api/session','/api/login'):
            if self.path=='/api/session' and current:
                if not current['enabled']:self.respond(403,dict(result='DEVICE_BLOCKED'));return
                self.respond(200,dict(authenticated=True,user=current['user'],role=current['role'],server_ms=now(),session_id=current['id']));return
            admin=self.path=='/api/login'
            if admin and (d.get('username')!='admin' or d.get('password')!='synthetic-only'):
                self.respond(401,dict(result='INVALID_CREDENTIALS'));return
            token=secrets.token_hex(32)
            with LOCK:
                identity=len(SESSIONS)
                name='admin' if admin else f'device-{identity+1}'
                SESSIONS[token]=dict(user=name,role='ADMIN' if admin else 'OPERATOR',id=identity,enabled=True,connected=False,heartbeat_ms=now(),last_activity=now(),idle_expired=False)
            self.respond(200,dict(authenticated=True,user=name,role=SESSIONS[token]['role'],server_ms=now(),session_id=identity),cookie=f'bfcs={token}; HttpOnly; SameSite=Strict; Path=/');return
        if not current or current['role']!='ADMIN':self.respond(403,dict(result='ADMIN_REQUIRED'));return
        target=next((session for session in SESSIONS.values() if session['id']==d.get('session_id') and session['user']==d.get('user')),None)
        if not target or target['role']=='ADMIN' or not isinstance(d.get('enabled'),bool):self.respond(400,dict(result='INVALID_ACCOUNT_UPDATE'));return
        with LOCK:
            target['enabled']=d['enabled']
            if not target['enabled']:
                for robot in ROBOTS:
                    if robot['owner']==target['user']:robot.update(owner='',locked=False,movement='STOP',routine=0,mode='MANUAL')
        self.respond(200,dict(result='OK'))
    def do_GET(self):
        if self.path=='/api/me':
            s=self.session();valid=s and s['enabled'];self.respond(200,dict(authenticated=True,user=s['user'],role=s['role'],server_ms=now(),ws_ticket='synthetic-ticket') if valid else dict(authenticated=False));return
        if self.path=='/api/fleet':self.respond(200,self.telemetry(None));return
        if self.path=='/ws':self.websocket();return
        name={'/':'index.html','/index.html':'index.html','/style.css':'style.css','/app.js':'app.js','/midi.js':'midi.js','/assets/music/thriller.mid':'assets/music/thriller.mid','/i18n.js':'i18n.js',**{'/assets/'+p.name:'assets/'+p.name for p in (ROOT/'web/assets').iterdir() if p.is_file()}}.get(self.path)
        if not name:self.respond(404,b'Not found','text/plain');return
        raw=(ROOT/'web'/name).read_bytes()
        if name=='index.html':raw=raw.replace(b'BEETLEBOT<small>',b'BEETLEBOT (QA)<small>')
        self.respond(200,raw,mimetypes.guess_type(name)[0] or 'text/plain')
    def telemetry(self,s):
        public=s is None
        if public:s=dict(user='',role='OBSERVER')
        robots=[]
        with LOCK:
            if DEMO['active']:
                DEMO['progress']=min(100,(now()-DEMO['started'])*100//DEMO['duration_ms'])
                if DEMO['progress']>=100:DEMO.update(active=False,phase='Lista',result='DEMO_COMPLETE')
            for i,r in enumerate(ROBOTS):
                online=SINGLE_ROBOT in (0,i+1)
                robots.append(dict(**r,online=online,controllable=online and not DEMO['active'],differential=True,demo_ready=True,demo_version=2,mac=f'02:00:00:00:00:{i+1:02x}',age_ms=20,profile='KS5002-v1' if i==0 else 'KE3059-v1',firmware='SYNTHETIC',last_seen_ms=now()-20,routines=63,ack_rtt_ms=12,ack_sequence=1,rx=100,sequence_gaps=0,heap=170000,min_heap=160000,stack_free_bytes=5000,watchdog_stops=0))
            data=dict(type='FLEET',version=1,synthetic=True,server_ms=now(),user=s['user'],role=s['role'],robots=robots,health=dict(stations=9,heap=150000,min_heap=140000,router_stack_bytes=5000,auth_stack_bytes=4500,max_loop_us=1100,ack_timeouts=0,udp_tx=100,queue_drops=0),sessions=[dict(id=a['id'],user=a['user'],connected=a['connected'],heartbeat_ms=a['heartbeat_ms'],expires_in_ms=1700000) for a in SESSIONS.values()],events=[dict(at_ms=0,text='SYNTHETIC UI fixture - no physical robots or gateway')],accounts=[dict(user=a['user'],session_id=a['id'],enabled=a['enabled']) for a in SESSIONS.values() if a['role']!='ADMIN' and not a.get('revoked')])
            data['demo']=dict(DEMO)
            data['control_expired']=s.get('idle_expired',False)
            if s['role']!='ADMIN':
                for key in ('sessions','accounts','events'):data.pop(key,None)
            return data
    def websocket(self):
        s=self.session()
        if not s:self.respond(401,dict(result='AUTH_REQUIRED'));return
        key=self.headers.get('Sec-WebSocket-Key','');accept=base64.b64encode(hashlib.sha1((key+'258EAFA5-E914-47DA-95CA-C5AB0DC85B11').encode()).digest()).decode()
        self.send_response(101);self.send_header('Upgrade','websocket');self.send_header('Connection','Upgrade');self.send_header('Sec-WebSocket-Accept',accept);self.end_headers()
        self.connection.settimeout(2);s['connected']=True;last=0
        def exact(n):
            b=b''
            while len(b)<n:
                c=self.connection.recv(n-len(b))
                if not c:raise EOFError()
                b+=c
            return b
        try:
            while True:
                if not s['enabled'] or s.get('revoked'):break
                if now()-s['last_activity']>=IDLE_MS:
                    with LOCK:
                        for robot in ROBOTS:
                            if robot['owner']==s['user']:
                                robot.update(owner='',movement='STOP',routine=0,mode='MANUAL',midi_playing=False)
                                if s['role']!='ADMIN':s['idle_expired']=True
                if now()-last>=500:self.connection.sendall(frame(self.telemetry(s)));last=now()
                if not select.select([self.connection],[],[],.02)[0]:continue
                h=exact(2);opcode=h[0]&15;length=h[1]&127
                if opcode==8:break
                if length==126:length=struct.unpack('!H',exact(2))[0]
                if length>1024:break
                mask=exact(4) if h[1]&128 else b'\0'*4;data=exact(length);d=json.loads(bytes(c^mask[i%4] for i,c in enumerate(data)))
                action=d.get('action');result='OK'
                with LOCK:
                    if action=='AUTH':self.connection.sendall(frame(dict(type='AUTH_OK',server_ms=now())));continue
                    if action=='PING':s['heartbeat_ms']=now();self.connection.sendall(frame(dict(type='PONG',server_ms=now(),request=d['sequence'])));continue
                    if action=='ACTIVITY':s['last_activity']=now();continue
                    if s.get('idle_expired'):self.connection.sendall(frame(dict(type='RESULT',result='SESSION_IDLE',request=d['sequence'])));continue
                    if action not in ('LEASE',):s['last_activity']=now()
                    r=next((r for r in ROBOTS if r['id']==d.get('robot_id')),None)
                    if action in ('DEMO_START','DEMO_TEST_START','DEMO_STOP'):
                        if s['role']!='ADMIN':result='ADMIN_REQUIRED'
                        elif action=='DEMO_STOP':DEMO.update(active=False,phase='Lista',result='DEMO_STOPPED')
                        elif DEMO['active']:result='DEMO_ACTIVE'
                        elif action=='DEMO_TEST_START':
                            index=next((i for i,robot in enumerate(ROBOTS) if robot is r),-1)
                            times=d.get('motion_ms',[])
                            if index<0:result='INVALID_ROBOT'
                            elif d.get('robot_mac','').lower()!=f'02:00:00:00:00:{index+1:02x}':result='DEMO_CALIBRATION_MISMATCH'
                            elif SINGLE_ROBOT not in (0,index+1):result='ROBOT_UNAVAILABLE'
                            elif d.get('step') not in TEST_STEPS or type(d.get('motion')) is not bool or (d['step']=='ANIMATIONS' and d['motion']):result='INVALID_COMMAND'
                            elif d['motion'] and (len(times)!=6 or any(type(t) is not int or not 100<=t<=6000 for t in times)):result='DEMO_CALIBRATION_REQUIRED'
                            elif r['owner'] or r['locked'] or r['movement']!='STOP':result='DEMO_ROBOTS_BUSY'
                            else:DEMO.update(active=True,test=True,robot_id=r['id'],step=d['step'],motion=d['motion'],phase='Prueba individual: '+d['step'],duration_ms=3000,progress=0,result='OK',started=now())
                        elif SINGLE_ROBOT:result='DEMO_FOUR_ROBOTS_REQUIRED'
                        elif any(r['owner'] for r in ROBOTS):result='DEMO_ROBOTS_BUSY'
                        else:DEMO.update(active=True,test=False,robot_id='',step='',motion=d.get('motion',False),phase='Cuenta atrás',duration_ms=60000,progress=0,result='OK',started=now())
                    elif DEMO['active'] and action not in ('STOP_ALL','STOP'):result='DEMO_ACTIVE'
                    elif action=='CLAIM':
                        if r['owner'] and r['owner']!=s['user']:result='ROBOT_ALREADY_ASSIGNED'
                        elif any(other['owner']==s['user'] and other!=r for other in ROBOTS):result='ALREADY_OWNS_ROBOT'
                        else:r.update(owner=s['user'],locked=False,assigned_at_ms=now())
                    elif action=='RELEASE' and r:
                        if s['role']!='ADMIN' and r['owner']!=s['user']:result='NOT_ROBOT_OWNER'
                        else:r.update(owner='',locked=False,movement='STOP',routine=0,mode='MANUAL')
                    elif action in ('LOCK','UNLOCK') and r:
                        if r['owner']!=s['user']:result='NOT_ROBOT_OWNER'
                        else:r.update(locked=action=='LOCK',movement='STOP',routine=0,mode='MANUAL')
                    elif action=='STOP_ALL':
                        DEMO.update(active=False,phase='Lista',result='DEMO_STOPPED')
                        for r in ROBOTS:r.update(owner='',movement='STOP',routine=0,mode='MANUAL')
                    elif action in ('MOVE','DRIVE') and r and r['owner']==s['user']:
                        if r['locked']:result='ROBOT_LOCKED'
                        else:r.update(mode='MANUAL',movement=('DRIVE' if d.get('left') or d.get('right') else 'STOP') if action=='DRIVE' else d['direction'],routine=0)
                    elif action=='MODE' and r and r['owner']==s['user']:
                        if r['locked']:result='ROBOT_LOCKED'
                        else:r.update(movement='AUTO',mode=d['mode'],routine=0)
                    elif action=='EFFECT' and r and r['owner']==s['user']:
                        if r['locked']:result='ROBOT_LOCKED'
                        elif d['effect']=='MIDI_BEGIN':r.update(midi_count=d['value'],midi_received=0,midi_playing=False)
                        elif d['effect']=='MIDI_CHUNK':r['midi_received']=d['value']+d['duration_ms']
                        elif d['effect']=='MIDI_PLAY':r['midi_playing']=True
                        elif d['effect']=='SERVO':r['sensors']['servo_deg']=d['value'];r.update(mode='MANUAL',movement='STOP',routine=0)
                    elif action=='ROUTINE' and r and r['owner']==s['user']:r.update(movement='ROUTINE',routine=d['routine'],mode='MANUAL')
                    elif action=='STOP' and r:r.update(movement='STOP',routine=0,mode='MANUAL',midi_playing=False)
                    elif action=='LOGOUT':s['revoked']=True;break
                if action not in ('MOVE','DRIVE','LEASE'):self.connection.sendall(frame(dict(type='RESULT',result=result,request=d['sequence'],command_sequence=1,server_ms=now())))
        except (OSError,EOFError,ValueError):pass
        finally:
            s['connected']=False
            with LOCK:
                for r in ROBOTS:
                    if r['owner']==s['user']:r.update(owner='',locked=False,movement='STOP',routine=0,mode='MANUAL')
        self.close_connection=True
if __name__=='__main__':
    print('SYNTHETIC UI fixture at http://127.0.0.1:8765 - password: synthetic-only',flush=True)
    ThreadingHTTPServer(('127.0.0.1',8765),Handler).serve_forever()
