#line 1 "/home/deepdevjose/Downloads/BeetleBot_IoT_Fleet/tests/robot_network_test.cpp"
#include <cassert>
#include <iostream>
#define BFCS_ENABLE_WIFI 1
#include "../BeetleBot_IoT_Fleet.ino"
static bool moving(){return fakeDuty[RobotPins::LEFT_PWM]||fakeDuty[RobotPins::RIGHT_PWM];}
static void advance(uint32_t now){fakeNow=now;loop();}
static void deliver(JsonDocument& d,uint32_t now,bool corrupt=false){char packet[bfcs::WireLimit];size_t n=bfcs::encode(d,provision::Robots[ROBOT_ID-1].key,packet);assert(n);if(corrupt)packet[n-4]^=1;fakeIncoming.push_back({std::string(packet,n)});advance(now);}
static void ir(uint32_t code,uint32_t now){IrReceiver.decodedIRData={code,0,uint16_t(code>>16),68,32,0,NEC};IrReceiver.available=true;advance(now);}
int main(){
    setup();advance(1000);assert(!moving());assert(fakeStoredIdentity==ROBOT_ID);
    assert(WiFi.joinedSSID==provision::SSID&&WiFi.joinedOpen==provision::OpenAccessPoint);
    assert(WiFi.joinedPassword==(provision::OpenAccessPoint?"":provision::WifiPassword));
    assert(WiFi.localIP()==IPAddress(192,168,4,10+ROBOT_ID));
    JsonDocument hello;assert(bfcs::decode(fakeOutgoing.front().data(),fakeOutgoing.front().size(),provision::Robots[ROBOT_ID-1].key,hello));
    assert(!strcmp(hello["type"],"HELLO"));
    assert(hello["demo"].as<unsigned>()==2);
    JsonDocument d;d["version"]=1;d["type"]="WELCOME";d["robot_id"]=hello["robot_id"];d["boot"]=hello["boot"];d["epoch"]="0123456789abcdef";d["hello_sequence"]=hello["hello_sequence"];
    deliver(d,1001);assert(!moving());
    assert(head.outputEnabled() && !head.isReady() && !head.positionSettled(1001));
    assert(!robotSensors.snapshot().distanceValid);
    d["type"]="COMMAND";d["sequence"]=1;d["command"]="MOVE";d["direction"]="BACKWARD";d["speed"]=80;d["ttl_ms"]=250;d["deadline_ms"]=1300;
    deliver(d,1050);assert(moving());assert(fakeDuty[RobotPins::LEFT_PWM]==175&&fakeDirection[RobotPins::LEFT_DIR]==HIGH);
    ir(IR_CODE_HASH,1060);ir(IR_CODE_3,1070);assert(!showcase.isActive()&&moving()); // IR can't steal a live network lease.
    deliver(d,1150);advance(1300);assert(!moving()); // Duplicate MOVE never extends deadline.
    d["sequence"]=2;d["command"]="ROUTINE";d["routine"]=1;d["deadline_ms"]=1650;
    deliver(d,1400);assert(showcase.isActive()&&moving());
    d["sequence"]=3;d["command"]="LEASE";d["deadline_ms"]=1750;deliver(d,1500);advance(1700);assert(showcase.isActive());
    advance(1750);assert(!showcase.isActive()&&!moving());
    d["sequence"]=4;d["deadline_ms"]=2050;deliver(d,1800);assert(!showcase.isActive()&&!moving()); // Lease cannot restart.
    for(unsigned scene=1;scene<=3;++scene){
        unsigned now=2200+scene*2000;d["sequence"]=scene*10;d["command"]="ROUTINE";d["routine"]=scene;d["deadline_ms"]=now+250;deliver(d,now);assert(showcase.isActive());
        ir(IR_CODE_OK,now+10);assert(!moving()&&!showcase.isActive());
        JsonDocument stopped;assert(bfcs::decode(fakeOutgoing.back().data(),fakeOutgoing.back().size(),provision::Robots[ROBOT_ID-1].key,stopped));
        assert(stopped["estop"].as<unsigned>()==scene);
        d["sequence"]=scene*10+1;d["command"]="LEASE";d["deadline_ms"]=now+300;deliver(d,now+100);assert(!moving());
    }
    d["sequence"]=40;d["command"]="MOVE";d["direction"]="FORWARD";d["deadline_ms"]=9500;deliver(d,9250,true);assert(!moving()); // Bad HMAC.
    d["deadline_ms"]=9000;deliver(d,9251);assert(!moving()); // Expired.
    d["deadline_ms"]=9550;d["robot_id"]="BB-999";deliver(d,9300);assert(!moving()); // Wrong identity.
    d["robot_id"]=hello["robot_id"];d["deadline_ms"]=9600;deliver(d,9350);assert(moving());
    d["sequence"]=41;d["command"]="STOP";d["deadline_ms"]=9650;deliver(d,9400);assert(!moving());
    d["sequence"]=40;d["command"]="MOVE";deliver(d,9420);assert(!moving()); // Reordered movement after STOP.
    d["sequence"]=42;d["epoch"]="aaaaaaaaaaaaaaaa";deliver(d,9450);assert(!moving());
    d["epoch"]="0123456789abcdef";d["deadline_ms"]=9800;deliver(d,9550);assert(moving());
    d["command"]="DRIVE";d["sequence"]=43;d["left"]=160;d["right"]=40;d["deadline_ms"]=9810;deliver(d,9560);
    assert(fakeDuty[RobotPins::LEFT_PWM]==160&&fakeDuty[RobotPins::RIGHT_PWM]==40);
    d["sequence"]=44;d["left"]=-80;d["right"]=0;d["deadline_ms"]=9820;deliver(d,9570);
    assert(fakeDirection[RobotPins::LEFT_DIR]==HIGH&&fakeDuty[RobotPins::LEFT_PWM]==175);
    assert(fakeDirection[RobotPins::RIGHT_DIR]==LOW&&fakeDuty[RobotPins::RIGHT_PWM]==0);
    d["sequence"]=45;d["left"]=0;d["right"]=0;d["deadline_ms"]=9830;deliver(d,9580);assert(!moving());
    d["sequence"]=46;d["left"]=160;d["right"]=-160;d["deadline_ms"]=9840;deliver(d,9590);assert(moving());
    advance(9840);assert(!moving()); // A differential command cannot outlive the same TTL.
    assert(hello["routines"]==63&&hello["features"]==1);
    assert(hello["modes"]==9);
    assert(!(hello["effects"].as<unsigned>()&(1u<<unsigned(bfcs::Effect::Servo))));
    fakeInput[RobotPins::LINE_LEFT]=fakeInput[RobotPins::LINE_RIGHT]=HIGH;
    d["sequence"]=50;d["command"]="MODE";d["mode"]="LINE";d["speed"]=100;d["threshold"]=3000;d["deadline_ms"]=10100;deliver(d,9850);advance(9870);assert(moving()&&robotFunctions.active());
    const auto beforeStatusLeft=fakeDuty[RobotPins::LEFT_PWM],beforeStatusRight=fakeDuty[RobotPins::RIGHT_PWM];
    const auto beforeStatusWrites=fakePwmWriteCount[RobotPins::LEFT_PWM]+fakePwmWriteCount[RobotPins::RIGHT_PWM];
    servoConsoleCommand("ROBOT STATUS",9870);
    assert(robotFunctions.mode()==bfcs::AutoMode::Line&&robotFunctions.active());
    assert(fakeDuty[RobotPins::LEFT_PWM]==beforeStatusLeft&&fakeDuty[RobotPins::RIGHT_PWM]==beforeStatusRight);
    assert(fakePwmWriteCount[RobotPins::LEFT_PWM]+fakePwmWriteCount[RobotPins::RIGHT_PWM]==beforeStatusWrites);
    d["sequence"]=51;d["command"]="EFFECT";d["effect"]="COLOR";d["value"]=0x123456;d["deadline_ms"]=10150;deliver(d,9900);assert(moving());advance(10100);assert(!moving()&&!robotFunctions.active());
    d["sequence"]=52;d["command"]="LEASE";d["deadline_ms"]=10350;deliver(d,10110);assert(!moving());
    d["sequence"]=53;d["command"]="MODE";d["deadline_ms"]=10450;deliver(d,10200);advance(10220);assert(moving());ir(IR_CODE_OK,10230);assert(!moving()&&!robotFunctions.active());
    d["sequence"]=54;d["command"]="LEASE";d["deadline_ms"]=10500;deliver(d,10250);assert(!moving());
    d["sequence"]=55;d["command"]="STOP";d["farewell"]=true;d["deadline_ms"]=10520;deliver(d,10270);
    assert(!moving()&&fakeTone==784);advance(10470);assert(fakeTone==659);
    deliver(d,10480);assert(fakeTone==659); // Duplicate STOP must not restart goodbye.
    d.remove("farewell");
    d["sequence"]=56;d["command"]="EFFECT";d["effect"]="MIDI_BEGIN";d["value"]=1;d["deadline_ms"]=10740;deliver(d,10490);
    d["sequence"]=57;d["effect"]="MIDI_CHUNK";d["value"]=0;d["duration_ms"]=1;d["notes"]="01b80064";d["deadline_ms"]=10750;deliver(d,10500);
    assert(robotFunctions.midi().received()==1);
    d["sequence"]=58;d["effect"]="MIDI_PLAY";d["value"]=0;d["deadline_ms"]=10760;deliver(d,10510);assert(fakeTone==440&&robotFunctions.midi().playing());
    JsonDocument last;
    for(const auto& packet:fakeOutgoing){assert(packet.size()<bfcs::WireLimit);assert(bfcs::decode(packet.data(),packet.size(),provision::Robots[ROBOT_ID-1].key,last));}
    // The expanded signed telemetry still fits with worst-case 32-bit counters.
    for(const char* key:{"sequence","clock_ms","hello_sequence","ack","last_command","heap","min_heap","stack","watchdog_stops","ir","estop"})last[key]=uint32_t(0xffffffff);
    last["s"]["age"]=uint32_t(0xffffffff);assert(measureJson(last)<bfcs::BodyLimit);
    // Demo emergency stops latch locally: an in-flight fresh DRIVE cannot
    // restart movement, even before the gateway receives the stop counter.
    d["sequence"]=60;d["command"]="STOP";d["demo_arm"]=true;d["deadline_ms"]=10750;deliver(d,10512);
    d.remove("demo_arm");d["sequence"]=61;d["command"]="DRIVE";d["left"]=80;d["right"]=80;d["deadline_ms"]=10750;deliver(d,10513);assert(moving());
    ir(IR_CODE_OK,10514);assert(!moving());
    d["sequence"]=62;d["deadline_ms"]=10750;deliver(d,10515);assert(!moving());
    d["sequence"]=63;d["command"]="STOP";d["deadline_ms"]=10750;deliver(d,10516);
    d["sequence"]=64;d["command"]="DRIVE";d["deadline_ms"]=10750;deliver(d,10517);assert(moving());
    d["sequence"]=65;d["command"]="STOP";d["demo_arm"]=true;d["deadline_ms"]=10850;deliver(d,10600);
    d.remove("demo_arm");d["sequence"]=66;d["command"]="DRIVE";deliver(d,10610);assert(moving());
    advance(10850);assert(!moving());
    d["sequence"]=67;d["deadline_ms"]=11100;deliver(d,10860);assert(!moving());
    WiFi.connection=0;advance(10870);assert(!moving()&&!robotFunctions.midi().playing()&&fakeTone==0); // Radio loss stops locally.
    // The servo display must follow commanded position even when ultrasound has no echo.
    head.setRelativeDegrees(25);
    for(unsigned i=1;i<=25;++i)head.update(11000+i*40);
    const int expectedAngle=25;
    assert(head.commandedRelativeDegrees()==expectedAngle);
    JsonDocument servoStatus;servoStatus["type"]="STATUS";
    appendRobotTelemetry(servoStatus,12100);
    assert(servoStatus["s"]["angle"]==expectedAngle&&!servoStatus["s"]["ok"].as<bool>());
    std::cout<<"Robot network adapter: signed registration, motor polarity, IR arbitration, routines, lease loss, STOP, replay and Wi-Fi loss passed ID="<<ROBOT_ID<<"\n";
}
