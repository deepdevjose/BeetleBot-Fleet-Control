#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/src/fleet/FleetCore.h"
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "RobotFeatures.h"

namespace bfcs {
constexpr uint8_t RobotCount = 4, UserCount = 1, SessionCount = 12;
// Ownership tolerates brief Wi-Fi jitter. Robot command TTL remains 250 ms.
constexpr uint32_t BrowserTimeoutMs = 1200, RobotTimeoutMs = 1200;
constexpr uint32_t SessionLifetimeMs = 30 * 60 * 1000;
constexpr uint32_t ControlIdleMs = 60000;
constexpr uint16_t MaxTtlMs = 300, MotorWatchdogMs = 500;
constexpr uint8_t MaxSpeed = 160;
constexpr size_t WireLimit = 1024, BodyLimit = 640;
inline bool elapsed(uint32_t now, uint32_t then, uint32_t ms) { return uint32_t(now - then) >= ms; }
inline bool newer(uint32_t seq, uint32_t last) { return int32_t(seq - last) > 0; }
inline bool freshDeadline(uint32_t now, uint32_t deadline, uint32_t maxAhead = MaxTtlMs) {
    const int32_t left = int32_t(deadline - now);
    return left > 0 && uint32_t(left) <= maxAhead;
}
inline int robotIndex(const char* id) {
    if (!id || strlen(id) != 6 || memcmp(id, "BB-00", 5) || id[5] < '1' || id[5] > '4') return -1;
    return id[5] - '1';
}
inline void robotId(int index, char out[7]) { memcpy(out, "BB-001", 7); out[5] = char('1' + index); }
enum class Action : uint8_t { Stop, Move, Routine, Lease, Drive, Mode, Effect };
enum class Direction : uint8_t { Forward, Backward, Left, Right };
inline const char* directionName(Direction d) {
    static const char* const names[] = {"FORWARD", "BACKWARD", "LEFT", "RIGHT"};
    return names[static_cast<unsigned>(d) % 4];
}
inline bool directionFrom(const char* s, Direction& d) {
    for (uint8_t i=0; i<4; ++i) if (s && !strcmp(s, directionName(static_cast<Direction>(i)))) { d=static_cast<Direction>(i); return true; }
    return false;
}
struct Command {
    Action action = Action::Stop;
    Direction direction = Direction::Forward;
    uint32_t sequence = 0, deadline = 0;
    uint16_t ttl = 250;
    uint8_t speed = 100, routine = 0;
    int16_t left = 0, right = 0;
    AutoMode mode=AutoMode::Manual;
    Effect effect=Effect::Off;
    int32_t value=0;
    uint16_t threshold=3000,duration=200;
    uint8_t pixels[8]={};
    uint8_t notes[64]={}; // Up to 16 packed frequency/duration pairs.
    bool farewell=false;
    bool demoArm=false; // STOP-only: require a new STOP after a demo emergency.
};

// This gate is checked before any routine or motor update, locally on the robot.
// STOP advances the sequence barrier; duplicates ACK without re-executing.
class MotorWatchdog {
public:
    enum class Result { Accepted, Duplicate, Rejected };
    void reset() { last_ = 0; haveSequence_ = active_ = false; routine_ = 0; mode_=false; }
    Result accept(const Command& c, uint32_t now) {
        if (haveSequence_ && c.sequence == last_) return Result::Duplicate;
        if ((haveSequence_ && !newer(c.sequence, last_)) || !c.sequence) return Result::Rejected;
        if (!freshDeadline(now, c.deadline) || c.ttl < 50 || c.ttl > MaxTtlMs ||
            int32_t(c.deadline - now) > c.ttl) return Result::Rejected;
        if (c.action == Action::Move && (c.speed == 0 || c.speed > MaxSpeed)) return Result::Rejected;
        if (c.action == Action::Drive && (c.left < -MaxSpeed || c.left > MaxSpeed || c.right < -MaxSpeed || c.right > MaxSpeed)) return Result::Rejected;
        if (c.action == Action::Routine && (c.routine < 1 || c.routine > 6)) return Result::Rejected;
        if(c.action==Action::Mode&&(!supportedMode(c.mode)||c.speed<20||c.speed>MaxSpeed||c.threshold>4095))return Result::Rejected;
        if(c.action==Action::Effect&&!validEffect(c.effect,c.value,c.duration))return Result::Rejected;
        // A lease cannot restart a stopped or expired routine.
        if (c.action == Action::Lease && (!active_ || (!routine_&&!mode_) || expired(now))) return Result::Rejected;
        last_ = c.sequence; haveSequence_ = true;
        // Auxiliary commands advance replay protection without extending motor permission.
        if(c.action==Action::Effect)return Result::Accepted;
        // Neutral differential drive is a stop, not a permission to move. It
        // still advances replay protection, but losing later packets cannot
        // manufacture a motor-watchdog fault while the wheels are stopped.
        if (c.action == Action::Stop || (c.action == Action::Drive && !c.left && !c.right)) {
            active_ = false; routine_ = 0; mode_=false; return Result::Accepted;
        }
        active_ = true; received_ = now; deadline_ = c.deadline;
        if (c.action == Action::Routine) {routine_ = c.routine;mode_=false;}
        if (c.action == Action::Move || c.action == Action::Drive) {routine_ = 0;mode_=false;}
        if(c.action==Action::Mode){routine_=0;mode_=true;}
        return Result::Accepted;
    }
    bool expired(uint32_t now) const {
        return active_ && (elapsed(now, received_, MotorWatchdogMs) || int32_t(now - deadline_) >= 0);
    }
    bool active() const { return active_; }
    void stop() { active_ = false; routine_ = 0;mode_=false; }
    uint32_t sequence() const { return last_; }
private:
    bool haveSequence_ = false, active_ = false;
    bool mode_=false;
    uint8_t routine_ = 0;
    uint32_t last_ = 0, received_ = 0, deadline_ = 0;
};

struct Session {
    bool used = false;
    bool idleExpired = false;
    uint32_t lastActivity = 0;
    uint32_t user = 0;
    bool enabled = true;
    char name[24] = {};
    char token[65] = {};
    char wsTicket[33] = {};
    uint32_t ticketCreated = 0;
    int fd = -1;
    uint32_t connection = 0, created = 0, lastHeartbeat = 0, browserSequence = 0;
};
struct Robot {
    bool registered = false, confirmed = false, stopPending = true;
    bool farewellPending = false;
    uint16_t midiReceived=0,midiCount=0;
    bool midiPlaying=false;
    char boot[17] = {}, epoch[17] = {}, mac[18] = {}, profile[32] = {}, firmware[24] = {};
    uint32_t ip = 0, lastSeen = 0, robotClock = 0, telemetrySequence = 0, txSequence = 0;
    uint32_t assignedAt = 0, ackSequence = 0, ackRtt = 0, rx = 0, gaps = 0;
    uint32_t heap = 0, minHeap = 0, stack = 0, watchdogStops = 0;
    int owner = -1;
    bool locked = false, differential = false;
    bool demo = false;
    uint8_t demoVersion = 0;
    uint32_t emergencyStops = 0;
    uint8_t modes=0, servoLimit=30;
    uint16_t effects=0;
    AutoMode mode=AutoMode::Manual;
    SensorSnapshot sensors;
    uint32_t irCode=0;
    uint8_t routines = 0, routine = 0;
    char movement[16] = "STOP";
};
struct Event { uint32_t at = 0; char text[80] = {}; };

// All callers serialize access. No I/O, hashing or allocations under this core's lock.
class FleetCore {
public:
    Session sessions[SessionCount];
    Robot robots[RobotCount];
    Event events[32];
    uint32_t eventCount = 0;
    uint32_t ownershipRevision = 0;
    bool demoActive = false;
    const char* sessionName(int index) const {
        return index >= 0 && index < SessionCount && sessions[index].used ? sessions[index].name : "";
    }

    bool setSessionEnabled(int index, bool enabled) {
        if (index < 0 || index >= SessionCount || !sessions[index].used || sessions[index].user == 0) return false;
        auto& session = sessions[index];
        session.enabled = enabled;
        if (!enabled) {
            releaseSessionRobots(index);
            session.fd = -1;
            memset(session.wsTicket, 0, sizeof(session.wsTicket));
        }
        return true;
    }

    void log(uint32_t now, const char* text) {
        auto& e = events[eventCount++ % 32]; e.at = now;
        strncpy(e.text, text, sizeof(e.text)-1); e.text[sizeof(e.text)-1]=0;
    }
    bool healthy(int r, uint32_t now) const {
        return r>=0 && r<RobotCount && robots[r].registered && robots[r].confirmed &&
            !elapsed(now, robots[r].lastSeen, RobotTimeoutMs);
    }
    bool controllable(int r, uint32_t now) const { return healthy(r,now) && !robots[r].stopPending; }
    int findToken(const char* token, uint32_t now, bool includeDisabled = false) const {
        if (!token || strlen(token)!=64) return -1;
        for (int i=0;i<SessionCount;++i) if (sessions[i].used && !sessions[i].idleExpired && (includeDisabled || sessions[i].enabled) && !elapsed(now,sessions[i].created,SessionLifetimeMs)) {
            unsigned diff=0; for (int j=0;j<64;++j) diff |= unsigned(sessions[i].token[j]^token[j]);
            if (!diff) return i;
        }
        return -1;
    }
    bool live(int s, uint32_t now) const {
        return s>=0 && s<SessionCount && sessions[s].used && sessions[s].enabled && sessions[s].fd>=0 &&
            !elapsed(now,sessions[s].created,SessionLifetimeMs) &&
            !elapsed(now,sessions[s].lastHeartbeat,BrowserTimeoutMs);
    }
    bool issueWsTicket(int s,const char* ticket,uint32_t now) {
        if(s<0||s>=SessionCount||!sessions[s].used||!sessions[s].enabled||sessions[s].idleExpired||
           elapsed(now,sessions[s].created,SessionLifetimeMs)||!ticket||strlen(ticket)!=32) return false;
        if(sessions[s].fd>=0&&!live(s,now)) {
            releaseSessionRobots(s);
            sessions[s].fd=-1;
        }
        memcpy(sessions[s].wsTicket,ticket,33);sessions[s].ticketCreated=now;return true;
    }
    int attachWsTicket(const char* ticket,int fd,uint32_t connection,uint32_t now,int* replacedFd=nullptr) {
        if(replacedFd)*replacedFd=-1;
        if(!ticket||strlen(ticket)!=32) return -1;
        for(int s=0;s<SessionCount;++s) {
            auto& session=sessions[s];
            if(!session.used||!session.enabled||session.idleExpired||!session.wsTicket[0]||
               elapsed(now,session.created,SessionLifetimeMs)||elapsed(now,session.ticketCreated,5000))continue;
            unsigned diff=0;for(int j=0;j<32;++j)diff|=unsigned(ticket[j]^session.wsTicket[j]);
            if(diff)continue;
            if(replacedFd)*replacedFd=session.fd;
            // Replace the old transport atomically. Its queued commands and close
            // callback retain the old connection generation and lose authority.
            if(session.fd>=0)releaseSessionRobots(s);
            memset(session.wsTicket,0,sizeof(session.wsTicket));
            session.fd=fd;session.connection=connection;session.lastHeartbeat=now;session.browserSequence=0;return s;
        }
        return -1;
    }
    void release(int r) {
        if(robots[r].owner>=0||robots[r].locked||!robots[r].stopPending)++ownershipRevision;
        robots[r].owner=-1; robots[r].locked=false; robots[r].assignedAt=0; robots[r].stopPending=true;
    }
    void suspendRobot(int r) {
        if(!robots[r].locked) {robots[r].locked=true;robots[r].stopPending=true;++ownershipRevision;}
    }
    const char* releaseBy(int s,int r,uint32_t now) {
        if(!live(s,now))return "SESSION_EXPIRED";
        if(r<0||r>=RobotCount)return "INVALID_ROBOT";
        if(robots[r].owner<0)return "OK"; // Repeating a completed release is harmless.
        if(sessions[s].user!=0 && robots[r].owner!=s)return "NOT_ROBOT_OWNER";
        release(r);return "STOP_REQUESTED";
    }
    const char* setLocked(int s,int r,bool value,uint32_t now) {
        if(!live(s,now))return "SESSION_EXPIRED";
        if(r<0||r>=RobotCount)return "INVALID_ROBOT";
        if(robots[r].owner!=s)return "NOT_ROBOT_OWNER";
        if(value){suspendRobot(r);return "STOP_REQUESTED";}
        if(!controllable(r,now))return "ROBOT_UNAVAILABLE";
        if(robots[r].locked)++ownershipRevision;
        robots[r].locked=false;return "OK";
    }
    void releaseSessionRobots(int session) {
        for (int robot = 0; robot < RobotCount; ++robot) {
            if (robots[robot].owner == session) release(robot);
        }
    }

    void revoke(int session) {
        releaseSessionRobots(session);
        sessions[session] = Session{};
    }

    int newSession(uint32_t user, const char* token, uint32_t now) {
        if (user == 0) {
            for (int index = 0; index < SessionCount; ++index) {
                if (sessions[index].used && sessions[index].user == 0) revoke(index);
            }
        }
        int available = -1;
        for (int index = 0; index < SessionCount; ++index) {
            if (sessions[index].used && elapsed(now, sessions[index].created, SessionLifetimeMs)) revoke(index);
            if (!sessions[index].used && available < 0 && (user == 0 || index < SessionCount - 1)) available = index;
        }
        if (available < 0) {
            for (int index = 0; index < SessionCount; ++index) {
                if (sessions[index].enabled && sessions[index].user != 0 && sessions[index].fd < 0 && elapsed(now, sessions[index].lastHeartbeat, 60000)) {
                    revoke(index);
                    available = index;
                    break;
                }
            }
        }
        if (available < 0) return -1;
        auto& session = sessions[available];
        session = Session{};
        session.used = true;
        session.user = user;
        session.created = session.lastHeartbeat = session.lastActivity = now;
        memcpy(session.token, token, 65);
        if (user == 0) snprintf(session.name, sizeof(session.name), "admin");
        else snprintf(session.name, sizeof(session.name), "device-%lu", static_cast<unsigned long>(user));
        return available;
    }

    int newVisitorSession(const char* token, uint32_t now) {
        ++visitorCounter_;
        if (visitorCounter_ == 0) ++visitorCounter_;
        return newSession(visitorCounter_, token, now);
    }

    void disconnected(int fd, uint32_t connection) {
        for (int index = 0; index < SessionCount; ++index) {
            if (sessions[index].used && sessions[index].fd == fd && sessions[index].connection == connection) {
                sessions[index].fd = -1;
                releaseSessionRobots(index);
            }
        }
    }
    const char* claim(int s, int r, uint32_t now) {
        if (!live(s,now)) return "SESSION_EXPIRED";
        if (demoActive) return "DEMO_ACTIVE";
        if (sessions[s].idleExpired) return "SESSION_IDLE";
        if (r<0 || r>=RobotCount) return "INVALID_ROBOT";
        if (!controllable(r,now)) return "ROBOT_UNAVAILABLE";
        if (robots[r].owner>=0 && robots[r].owner!=s) return "ROBOT_ALREADY_ASSIGNED";
        for (int i=0;i<RobotCount;++i) if (i!=r && robots[i].owner==s) return "ALREADY_OWNS_ROBOT";
        if (robots[r].owner < 0) { robots[r].assignedAt=now;robots[r].locked=false;sessions[s].lastActivity=now;++ownershipRevision; }
        robots[r].owner=s;
        return "OK";
    }
    const char* authorize(int s,int r,uint32_t now) const {
        if (!live(s,now)) return "SESSION_EXPIRED";
        if (demoActive) return "DEMO_ACTIVE";
        if (sessions[s].idleExpired) return "SESSION_IDLE";
        if (r<0 || r>=RobotCount) return "INVALID_ROBOT";
        if (!controllable(r,now)) return "ROBOT_UNAVAILABLE";
        if (robots[r].owner!=s) return "NOT_ROBOT_OWNER";
        if (robots[r].locked) return "ROBOT_LOCKED";
        return "OK";
    }
    bool activity(int s,uint32_t now) {
        if(!live(s,now)||sessions[s].idleExpired)return false;
        sessions[s].lastActivity=now;return true;
    }
    void reportMidiPlayback(int r, bool playing, uint32_t now) {
        auto& robot = robots[r];
        const bool activePlayback = playing && !robot.stopPending;
        // The first silent report can arrive before the STOP acknowledgement.
        const bool playbackEnded = !playing && robot.midiPlaying;
        if ((activePlayback || playbackEnded) && healthy(r,now) && !robot.locked) {
            activity(robot.owner,now);
        }
        robot.midiPlaying = playing;
    }
    void tick(uint32_t now) {
        for (int s=0;s<SessionCount;++s) if (sessions[s].used) {
            if (elapsed(now,sessions[s].created,SessionLifetimeMs)) { revoke(s); continue; }
            if(!sessions[s].idleExpired&&elapsed(now,sessions[s].lastActivity,ControlIdleMs)) {
                for(int r=0;r<RobotCount;++r)if(robots[r].owner==s) {
                    robots[r].farewellPending=true;
                    release(r);
                    // End the driving session; admin dashboard remains available.
                    if(sessions[s].user!=0)sessions[s].idleExpired=true;
                    log(now,"Driving ended after 60 seconds without user activity");
                }
            }
            if (!live(s,now)) {
                releaseSessionRobots(s);
                if (sessions[s].fd >= 0) {
                    // Retain the browser cookie while allowing a new socket after heartbeat loss.
                    sessions[s].fd = -1;
                    memset(sessions[s].wsTicket, 0, sizeof(sessions[s].wsTicket));
                }
            }
        }
        for (int r=0;r<RobotCount;++r) if (robots[r].registered && !healthy(r,now)) {
            if (robots[r].owner>=0) release(r);
            robots[r].confirmed=false; robots[r].stopPending=true;
        }
    }
private:
    uint32_t visitorCounter_ = 0;
};
} // namespace bfcs
