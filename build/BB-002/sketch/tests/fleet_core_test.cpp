#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/fleet_core_test.cpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>
#include "../src/fleet/FleetCore.h"
using namespace bfcs;
static const char token[]="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
static int session(FleetCore& c,int user,uint32_t now,int fd=10) {
    char t[65];memcpy(t,token,65);t[0]=char('a'+user);int s=c.newSession(user,t,now);
    assert(s>=0);c.sessions[s].fd=fd;c.sessions[s].connection=fd;return s;
}
static void healthy(FleetCore& c,int r,uint32_t now) {
    c.robots[r].registered=c.robots[r].confirmed=true;c.robots[r].stopPending=false;c.robots[r].lastSeen=now;
}
int main() {
    // Transport heartbeats and autonomous leases never count as user activity.
    for(uint32_t start: {1000u,0xfffffff0u}) {
        FleetCore idle;int owner=session(idle,1,start);healthy(idle,0,start);idle.claim(owner,0,start);
        for(unsigned ms=1000;ms<ControlIdleMs;ms+=1000){
            idle.sessions[owner].lastHeartbeat=start+ms;idle.robots[0].lastSeen=start+ms;idle.tick(start+ms);
            assert(idle.robots[0].owner==owner);
        }
        idle.sessions[owner].lastHeartbeat=start+ControlIdleMs;idle.robots[0].lastSeen=start+ControlIdleMs;
        idle.tick(start+ControlIdleMs);
        assert(idle.robots[0].owner<0&&idle.robots[0].stopPending&&idle.robots[0].farewellPending);
        assert(idle.sessions[owner].idleExpired&&idle.findToken(idle.sessions[owner].token,start+ControlIdleMs)<0);
        assert(!idle.activity(owner,start+ControlIdleMs));
        healthy(idle,0,start+ControlIdleMs);
        assert(!strcmp(idle.claim(owner,0,start+ControlIdleMs),"SESSION_IDLE"));
        int next=session(idle,2,start+ControlIdleMs,11);
        assert(!strcmp(idle.claim(next,0,start+ControlIdleMs),"OK"));
    }
    FleetCore active;int activeOwner=session(active,1,1000);healthy(active,0,1000);active.claim(activeOwner,0,1000);
    active.sessions[activeOwner].lastHeartbeat=60000;active.robots[0].lastSeen=60000;
    assert(active.activity(activeOwner,60000));active.tick(60000);assert(active.robots[0].owner==activeOwner);
    active.sessions[activeOwner].lastHeartbeat=119999;active.robots[0].lastSeen=119999;active.tick(119999);assert(active.robots[0].owner==activeOwner);
    active.sessions[activeOwner].lastHeartbeat=120000;active.robots[0].lastSeen=120000;active.tick(120000);assert(active.robots[0].owner<0);
    for (const bool manualStop : {false,true}) {
        FleetCore music;
        const int owner = session(music,1,0);
        healthy(music,0,0);
        assert(!strcmp(music.claim(owner,0,0),"OK"));
        const uint32_t songEnd = 2 * ControlIdleMs;
        for (uint32_t now = 0; now <= songEnd + ControlIdleMs; now += 1000) {
            music.sessions[owner].lastHeartbeat = now;
            music.robots[0].lastSeen = now;
            if (manualStop && now == songEnd) music.robots[0].stopPending = true;
            music.reportMidiPlayback(0,now < songEnd,now);
            if (manualStop && now == songEnd) music.robots[0].stopPending = false;
            music.tick(now);
            if (now < songEnd + ControlIdleMs) assert(music.robots[0].owner == owner);
        }
        assert(music.sessions[owner].lastActivity == songEnd);
        assert(music.sessions[owner].idleExpired && music.robots[0].owner < 0);
    }
    {
        FleetCore music;
        const int owner = session(music,1,0);
        healthy(music,0,0);
        assert(!strcmp(music.claim(owner,0,0),"OK"));
        music.reportMidiPlayback(0,true,0);
        music.robots[0].lastSeen = BrowserTimeoutMs;
        music.reportMidiPlayback(0,true,BrowserTimeoutMs);
        music.tick(BrowserTimeoutMs);
        assert(music.sessions[owner].lastActivity == 0);
        assert(music.robots[0].owner < 0 && music.robots[0].stopPending);
    }
    assert(robotIndex("BB-001")==0&&robotIndex("BB-004")==3);
    assert(robotIndex("BB-005")==-1&&robotIndex(nullptr)==-1);
    FleetCore core;
    int first=session(core,1,1000),second=session(core,2,1000,11),admin=session(core,0,1000,12);
    healthy(core,0,1000);healthy(core,1,1000);
    assert(!strcmp(core.claim(first,0,1000),"OK"));
    assert(!strcmp(core.claim(second,0,1000),"ROBOT_ALREADY_ASSIGNED"));
    assert(!strcmp(core.authorize(second,0,1000),"NOT_ROBOT_OWNER"));
    assert(!strcmp(core.claim(first,1,1000),"ALREADY_OWNS_ROBOT"));
    assert(!strcmp(core.releaseBy(second,0,1000),"NOT_ROBOT_OWNER"));
    assert(!strcmp(core.setLocked(first,0,true,1000),"STOP_REQUESTED"));
    assert(core.robots[0].owner==first&&core.robots[0].locked);
    core.robots[0].stopPending=false;
    assert(!strcmp(core.authorize(first,0,1000),"ROBOT_LOCKED"));
    assert(!strcmp(core.setLocked(first,0,false,1000),"OK"));
    assert(!strcmp(core.releaseBy(first,0,1000),"STOP_REQUESTED"));
    assert(core.robots[0].owner<0&&core.robots[0].stopPending);
    assert(!strcmp(core.claim(second,0,1000),"ROBOT_UNAVAILABLE"));
    healthy(core,0,1000);assert(!strcmp(core.claim(second,0,1000),"OK"));
    assert(!strcmp(core.releaseBy(admin,0,1000),"STOP_REQUESTED"));
    // A stale close callback cannot release a different connection's robot.
    healthy(core,0,1000);core.claim(first,0,1000);
    core.disconnected(10,999);assert(core.robots[0].owner==first);
    core.disconnected(10,10);assert(core.robots[0].owner<0&&core.robots[0].stopPending);
    healthy(core,0,1000);assert(!strcmp(core.claim(second,0,1000),"OK"));
    core.tick(1000+BrowserTimeoutMs);assert(core.robots[0].owner<0&&core.robots[0].stopPending);
    FleetCore stale;int s=session(stale,1,1000);healthy(stale,0,1000);stale.claim(s,0,1000);
    stale.sessions[s].lastHeartbeat=2200;stale.tick(2200);
    assert(!stale.healthy(0,2200)&&stale.robots[0].owner<0);
    FleetCore expiry;s=session(expiry,1,0);healthy(expiry,0,0);expiry.claim(s,0,0);
    expiry.tick(SessionLifetimeMs);assert(!expiry.sessions[s].used&&expiry.robots[0].owner<0);
    // Two devices claim atomically under the gateway's shared serialization.
    FleetCore race;healthy(race,0,100);int x=session(race,1,100),y=session(race,2,100,12);std::mutex lock;int wins=0;
    std::thread t1([&]{std::lock_guard<std::mutex> g(lock);if(!strcmp(race.claim(x,0,100),"OK"))++wins;});
    std::thread t2([&]{std::lock_guard<std::mutex> g(lock);if(!strcmp(race.claim(y,0,100),"OK"))++wins;});
    t1.join();t2.join();assert(wins==1);
    FleetCore roll;uint32_t now=0xfffffff0;s=session(roll,1,now);healthy(roll,0,now);roll.claim(s,0,now);
    roll.tick(now+BrowserTimeoutMs-1);assert(roll.robots[0].owner==s);roll.tick(now+BrowserTimeoutMs);assert(roll.robots[0].owner<0);
    FleetCore blocked;int visitor=session(blocked,1,1000),administrator=session(blocked,0,1000,11);
    healthy(blocked,0,1000);blocked.claim(visitor,0,1000);
    char savedToken[65];memcpy(savedToken,blocked.sessions[visitor].token,65);
    assert(!blocked.setSessionEnabled(administrator,false));
    assert(blocked.setSessionEnabled(visitor,false));assert(!blocked.live(visitor,1001));
    assert(blocked.robots[0].owner<0&&blocked.robots[0].stopPending);
    assert(blocked.findToken(savedToken,1001)<0&&blocked.findToken(savedToken,1001,true)==visitor);
    assert(blocked.setSessionEnabled(visitor,true));assert(blocked.findToken(savedToken,1002)==visitor);
    // Every new visitor gets a distinct identity. Reusing one browser retains its own token.
    FleetCore devices;int a=devices.newVisitorSession(token,1000);char otherToken[65];memcpy(otherToken,token,65);otherToken[0]='f';
    int b=devices.newVisitorSession(otherToken,1000);assert(a!=b&&strcmp(devices.sessionName(a),devices.sessionName(b)));
    assert(devices.findToken(token,1001)==a&&devices.findToken(otherToken,1001)==b);
    FleetCore tickets;int ts=tickets.newVisitorSession(token,1000);
    const char* ticket="1234567890abcdef1234567890abcdef";
    assert(tickets.attachWsTicket(ticket,22,22,1000)<0);
    assert(tickets.issueWsTicket(ts,ticket,1000));assert(tickets.attachWsTicket("invalid",22,22,1001)<0);
    assert(tickets.attachWsTicket(ticket,22,22,1001)==ts);assert(tickets.attachWsTicket(ticket,23,23,1002)<0);
    assert(tickets.issueWsTicket(ts,ticket,1002));tickets.disconnected(22,22);
    assert(tickets.issueWsTicket(ts,ticket,1003));assert(tickets.attachWsTicket(ticket,23,23,6003)<0);
    assert(tickets.issueWsTicket(ts,ticket,6004));tickets.setSessionEnabled(ts,false);
    assert(tickets.attachWsTicket(ticket,23,23,6005)<0);
    FleetCore ticketRollover;ts=ticketRollover.newVisitorSession(token,0xfffffff0);
    assert(ticketRollover.issueWsTicket(ts,ticket,0xfffffff0));
    assert(ticketRollover.attachWsTicket(ticket,30,30,uint32_t(0xfffffff0+4999))==ts);
    // Abrupt network loss permits same-cookie recovery without waiting for TCP cleanup.
    FleetCore reconnect;
    int recovered=reconnect.newVisitorSession(token,1000);
    assert(reconnect.issueWsTicket(recovered,ticket,1000));
    assert(reconnect.attachWsTicket(ticket,22,100,1001)==recovered);
    healthy(reconnect,0,1001);assert(!strcmp(reconnect.claim(recovered,0,1001),"OK"));
    const uint32_t lostAt=1001+BrowserTimeoutMs;
    reconnect.tick(lostAt);
    assert(reconnect.sessions[recovered].fd==-1&&reconnect.sessions[recovered].wsTicket[0]==0);
    assert(reconnect.findToken(token,lostAt)==recovered);
    assert(reconnect.robots[0].owner<0&&reconnect.robots[0].stopPending);
    assert(reconnect.attachWsTicket(ticket,22,101,lostAt+1)<0);
    const char* freshTicket="abcdef1234567890abcdef1234567890";
    assert(reconnect.issueWsTicket(recovered,freshTicket,lostAt+1));
    reconnect.tick(lostAt+2); // Unconnected sessions keep their fresh pending ticket.
    assert(reconnect.attachWsTicket(freshTicket,22,101,lostAt+2)==recovered);
    healthy(reconnect,0,lostAt+2);assert(!strcmp(reconnect.claim(recovered,0,lostAt+2),"OK"));
    reconnect.disconnected(22,100); // Old close callback with a reused descriptor.
    assert(reconnect.live(recovered,lostAt+2)&&reconnect.robots[0].owner==recovered);
    // Reload before the old TCP connection closes. The new generation takes
    // authority only after AUTH and an old close cannot revoke its reservation.
    assert(reconnect.issueWsTicket(recovered,ticket,lostAt+3));
    assert(reconnect.robots[0].owner==recovered);
    int replacedFd=-1;
    assert(reconnect.attachWsTicket(ticket,24,102,lostAt+4,&replacedFd)==recovered);
    assert(replacedFd==22);
    assert(reconnect.robots[0].owner<0&&reconnect.robots[0].stopPending);
    assert(!strcmp(reconnect.claim(recovered,0,lostAt+4),"ROBOT_UNAVAILABLE"));
    healthy(reconnect,0,lostAt+4);
    assert(!strcmp(reconnect.claim(recovered,0,lostAt+4),"OK"));
    reconnect.disconnected(22,101);
    assert(reconnect.robots[0].owner==recovered);
    assert(!strcmp(reconnect.releaseBy(recovered,0,lostAt+5),"STOP_REQUESTED"));
    const auto releasedRevision=reconnect.ownershipRevision;
    reconnect.robots[0].stopPending=false;
    assert(!strcmp(reconnect.releaseBy(recovered,0,lostAt+6),"OK"));
    assert(!reconnect.robots[0].stopPending&&reconnect.ownershipRevision==releasedRevision);
    // A heartbeat timeout between ticket issuance and AUTH cannot erase it.
    assert(reconnect.issueWsTicket(recovered,freshTicket,lostAt+BrowserTimeoutMs+5));
    reconnect.tick(lostAt+BrowserTimeoutMs+6);
    assert(reconnect.attachWsTicket(freshTicket,25,103,lostAt+BrowserTimeoutMs+7)==recovered);
    FleetCore capacity;
    for (int i=0;i<SessionCount-1;++i) assert(capacity.newVisitorSession(token,1000)>=0);
    assert(capacity.newVisitorSession(token,1000)<0);
    assert(capacity.newSession(0,token,1000)>=0); // Administration has a reserved slot.
    MotorWatchdog gate;Command move;move.action=Action::Move;move.sequence=1;move.deadline=1250;
    assert(gate.accept(move,1000)==MotorWatchdog::Result::Accepted);assert(!gate.expired(1249));assert(gate.expired(1250));
    assert(gate.accept(move,1100)==MotorWatchdog::Result::Duplicate);assert(gate.expired(1250)); // Never extend TTL.
    Command stop=move;stop.action=Action::Stop;stop.sequence=3;stop.deadline=1400;
    assert(gate.accept(stop,1200)==MotorWatchdog::Result::Accepted&&!gate.active());
    move.sequence=2;move.deadline=1400;assert(gate.accept(move,1200)==MotorWatchdog::Result::Rejected);
    move.sequence=4;move.deadline=1200;assert(gate.accept(move,1200)==MotorWatchdog::Result::Rejected);
    move.deadline=1600;assert(gate.accept(move,1200)==MotorWatchdog::Result::Rejected); // Future beyond TTL.
    move.deadline=1400;move.speed=161;assert(gate.accept(move,1200)==MotorWatchdog::Result::Rejected);
    Command routine=move;routine.action=Action::Routine;routine.speed=100;routine.routine=3;
    assert(gate.accept(routine,1200)==MotorWatchdog::Result::Accepted);
    Command lease=routine;lease.action=Action::Lease;lease.sequence=5;lease.deadline=1500;
    assert(gate.accept(lease,1300)==MotorWatchdog::Result::Accepted);assert(gate.expired(1500));
    lease.sequence=6;lease.deadline=1700;assert(gate.accept(lease,1500)==MotorWatchdog::Result::Rejected); // Expired routines cannot restart.
    gate.stop();assert(gate.accept(lease,1500)==MotorWatchdog::Result::Rejected);
    gate.reset();move.sequence=0xfffffffe;move.speed=100;move.deadline=uint32_t(0xfffffff0+200);
    assert(gate.accept(move,0xfffffff0)==MotorWatchdog::Result::Accepted);assert(gate.expired(uint32_t(0xfffffff0+200)));
    move.sequence=1;move.deadline=300;assert(gate.accept(move,100)==MotorWatchdog::Result::Accepted);
    for(uint32_t start:{1000u,0xffffff00u}) {
        MotorWatchdog neutral;
        Command drive;drive.action=Action::Drive;drive.sequence=1;drive.left=90;drive.right=-90;drive.deadline=start+250;
        assert(neutral.accept(drive,start)==MotorWatchdog::Result::Accepted&&neutral.active());
        drive.sequence=2;drive.left=drive.right=0;drive.deadline=start+270;
        assert(neutral.accept(drive,start+20)==MotorWatchdog::Result::Accepted&&!neutral.active());
        // Losing all packets after a neutral command cannot trigger a moving
        // watchdog, and an older nonzero command remains behind the barrier.
        assert(!neutral.expired(start+2000));
        drive.sequence=1;drive.left=90;drive.right=-90;drive.deadline=start+300;
        assert(neutral.accept(drive,start+50)==MotorWatchdog::Result::Rejected);
        drive.sequence=3;drive.deadline=start+300;
        assert(neutral.accept(drive,start+50)==MotorWatchdog::Result::Accepted&&neutral.active());
        assert(!neutral.expired(start+299)&&neutral.expired(start+300));
    }
    std::cout<<"Fleet core: ownership races, authorization, disconnects, expiry, replay, deadlines and routine watchdog passed\n";
}
