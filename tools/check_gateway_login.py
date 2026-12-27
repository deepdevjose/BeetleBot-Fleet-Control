#!/usr/bin/env python3
"""Test real gateway access without motor commands; temporarily block/unblock one test browser session."""
import argparse,asyncio,getpass,http.cookiejar,json,subprocess,time,urllib.error,urllib.request
from pathlib import Path
BASE='http://192.168.4.1'
def command(*args):return subprocess.check_output(args,text=True,timeout=20).strip()
class Client:
    def __init__(self):
        self.jar=http.cookiejar.CookieJar()
        self.http=urllib.request.build_opener(urllib.request.ProxyHandler({}),urllib.request.HTTPCookieProcessor(self.jar))
    def request(self,path,body=None):
        data=json.dumps(body).encode() if body is not None else None
        headers={'Origin':BASE,'X-BFCS':'1','Content-Type':'application/json'} if body is not None else {}
        started=time.monotonic();req=urllib.request.Request(BASE+path,data=data,headers=headers)
        try:
            with self.http.open(req,timeout=8) as r:result={'status':r.status,'body':json.loads(r.read())}
        except urllib.error.HTTPError as e:result={'status':e.code,'body':json.loads(e.read())}
        result['elapsed_ms']=round((time.monotonic()-started)*1000);return result
    def cookie(self):return '; '.join(f'{c.name}={c.value}' for c in self.jar)
async def exercise(password,report):
    from websockets.asyncio.client import connect
    from websockets.exceptions import ConnectionClosed
    admin,visitor,second,guest,recovery=Client(),Client(),Client(),Client(),Client()
    sockets=[];tasks=[];counts={};identity=None;restore_needed=False
    async def http(client,path,body=None):return await asyncio.to_thread(client.request,path,body)
    async def observe(name,client):
        me=(await http(client,'/api/me'))['body'];assert me['authenticated'] and me['ws_ticket']
        clock=me['server_ms'];started=time.monotonic();seq=0
        socket=await connect('ws://192.168.4.1/ws',origin=BASE,additional_headers={'Cookie':client.cookie()},proxy=None,ping_interval=None,open_timeout=5)
        sockets.append(socket);counts[name]={'PONG':0,'FLEET':0}
        await socket.send(json.dumps({'version':1,'action':'AUTH','ticket':me['ws_ticket']}))
        async def heartbeat():
            nonlocal seq
            try:
                while True:
                    seq+=1
                    await socket.send(json.dumps({'version':1,'sequence':seq,'at_ms':(clock+round((time.monotonic()-started)*1000))&0xffffffff,'action':'PING'}))
                    await asyncio.sleep(.1)
            except ConnectionClosed:pass
        async def receive():
            try:
                async for packet in socket:
                    data=json.loads(packet);kind=data.get('type','?');counts[name][kind]=counts[name].get(kind,0)+1
                    if name=='admin' and kind=='FLEET':
                        assert all(account['user'].startswith('device-') for account in data['accounts'])
            except ConnectionClosed:pass
        tasks.extend([asyncio.create_task(heartbeat()),asyncio.create_task(receive())]);return socket
    try:
        public=await http(guest,'/api/fleet');assert public['status']==200
        data=public['body'];assert data['role']=='OBSERVER' and len(data['robots'])==4
        assert not any(key in data for key in ('sessions','accounts','events','token','operators'))
        report['checks']['public_dashboard']={'status':200,'robots':4,'private_session_data':False}
        assert (await http(guest,'/api/me'))['body']=={'authenticated':False}
        try:
            async with connect('ws://192.168.4.1/ws',origin=BASE,proxy=None,open_timeout=5) as unauthenticated:
                await unauthenticated.send(json.dumps({'version':1,'action':'PING','sequence':1,'at_ms':0}))
                await asyncio.wait_for(unauthenticated.recv(),2)
                raise AssertionError('Unauthenticated frame accepted')
        except ConnectionClosed:pass
        report['checks']['unauthenticated_control_rejected']=True
        report['checks']['admin_login']=await http(admin,'/api/login',{'username':'admin','password':password})
        assert report['checks']['admin_login']['status']==200
        assert (await http(admin,'/api/session',{}))['body']['role']=='ADMIN'
        assert len(admin.cookie())==69 and all(character in '0123456789abcdef' for character in admin.cookie()[5:])
        first=await http(visitor,'/api/session',{});other=await http(second,'/api/session',{})
        assert first['status']==other['status']==200
        identity=first['body'];assert identity['user']!=other['body']['user'] and visitor.cookie()!=second.cookie()
        repeated=await http(visitor,'/api/session',{});assert repeated['body']['user']==identity['user']
        report['checks']['automatic_session_ms']=first['elapsed_ms']
        report['checks']['distinct_browser_sessions']=True;report['checks']['same_browser_retains_session']=True
        await observe('admin',admin);visitor_socket=await observe('visitor',visitor);await observe('second',second)
        await asyncio.sleep(1.2)
        assert all(counts[name]['PONG']>0 and counts[name]['FLEET']>0 for name in counts)
        # Reconnect before TCP cleanup, while the original socket is still live.
        # The replaced tab must receive a distinct close code and stop retrying.
        await observe('replacement',visitor)
        await asyncio.sleep(.5)
        assert visitor_socket.close_code==4001
        assert counts['replacement']['PONG']>0
        report['checks']['live_socket_replacement_close_code']=4001
        await visitor_socket.close()
        before=counts['replacement']['PONG'];await asyncio.sleep(.3)
        assert counts['replacement']['PONG']>before
        report['checks']['active_connection_replaced_without_cookie_reset']=True
        change={'session_id':identity['session_id'],'user':identity['user'],'enabled':False}
        assert (await http(visitor,'/api/accounts',change))['status']==403
        report['checks']['visitor_cannot_manage_access']=True
        assert (await http(admin,'/api/accounts',change))['status']==200;restore_needed=True
        assert (await http(visitor,'/api/me'))['body']=={'authenticated':False}
        blocked=await http(visitor,'/api/session',{})
        assert blocked['status']==403 and blocked['body']['result']=='DEVICE_BLOCKED'
        assert (await http(visitor,'/api/fleet'))['status']==200
        await asyncio.sleep(.5);before=counts['visitor']['PONG'];await asyncio.sleep(.5);assert counts['visitor']['PONG']==before
        report['checks']['block_rejects_cookie_and_stops_ws']=True
        await visitor_socket.close()
        assert (await http(admin,'/api/accounts',dict(change,enabled=True)))['status']==200;restore_needed=False
        assert (await http(visitor,'/api/session',{}))['body']['user']==identity['user']
        report['checks']['unblock_restores_browser_access']=True
        bad=await http(guest,'/api/login',{'username':'admin','password':'deliberately-incorrect'})
        assert bad['status']==401;report['checks']['wrong_admin_password_rejected']=True
        # Keep the old TCP socket open while withholding application heartbeats.
        lost_identity=(await http(recovery,'/api/session',{}))['body']['user']
        lost_me=(await http(recovery,'/api/me'))['body']
        old_socket=await connect('ws://192.168.4.1/ws',origin=BASE,additional_headers={'Cookie':recovery.cookie()},proxy=None,ping_interval=None,open_timeout=5)
        sockets.append(old_socket)
        await old_socket.send(json.dumps({'version':1,'action':'AUTH','ticket':lost_me['ws_ticket']}))
        while True:
            packet=json.loads(await asyncio.wait_for(old_socket.recv(),2))
            if packet.get('type')=='AUTH_OK':break
        await asyncio.sleep(1.4)
        recovered_me=(await http(recovery,'/api/me'))['body']
        assert recovered_me['user']==lost_identity and recovered_me['ws_ticket']
        await observe('recovered',recovery)
        await asyncio.sleep(.5)
        assert counts['recovered']['PONG']>0
        await old_socket.close()
        before=counts['recovered']['PONG'];await asyncio.sleep(.5)
        assert counts['recovered']['PONG']>before
        report['checks']['heartbeat_timeout_allows_same_cookie_reconnection']=True
        report['checks']['old_socket_close_preserves_reconnected_session']=True
        report['checks']['websocket_frames']=counts;report['pass']=True
    finally:
        if restore_needed and identity:
            report['test_device_restored']=(await http(admin,'/api/accounts',{'session_id':identity['session_id'],'user':identity['user'],'enabled':True}))['status']==200
        for task in tasks:task.cancel()
        results=await asyncio.gather(*tasks,return_exceptions=True)
        for result in results:
            if isinstance(result,Exception) and not isinstance(result,ConnectionClosed):raise result
        await asyncio.gather(*(socket.close() for socket in sockets),return_exceptions=True)
        for client in (visitor,second,recovery,admin):
            try:await http(client,'/api/logout',{})
            except Exception:pass
def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--temporary-wifi',action='store_true');ap.add_argument('--showcase',action='store_true');ap.add_argument('--output',default='build/validation/access-live.json');args=ap.parse_args()
    password=('admin'+chr(32)+'123') if args.showcase else getpass.getpass('Administrator password: ')
    prior=None;report={'source':'real ESP32 HTTP/WS','motor_commands_sent':0,'checks':{}}
    try:
        if args.temporary_wifi:
            prior=command('nmcli','-g','GENERAL.CONNECTION','device','show','wlp0s20f3');command('nmcli','connection','up','id','BeetleBot-Fleet','ifname','wlp0s20f3')
        asyncio.run(exercise(password,report))
    except Exception as error:report['error']=f'{type(error).__name__}: {error}';report['pass']=False
    finally:
        password=''
        if args.temporary_wifi and prior and prior!='BeetleBot-Fleet':
            try:command('nmcli','connection','up','id',prior,'ifname','wlp0s20f3');report['previous_network_restored']=True
            except Exception as error:report['restore_error']=str(error)
        output=Path(args.output);output.parent.mkdir(parents=True,exist_ok=True);output.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
    return 0 if report.get('pass') else 1
if __name__=='__main__':raise SystemExit(main())
