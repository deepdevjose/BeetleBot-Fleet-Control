import os,termios,fcntl,struct,time,select
from pathlib import Path
fd=os.open('/dev/ttyUSB0',os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
received=bytearray()
def modem(operation,flag):fcntl.ioctl(fd,operation,struct.pack('I',flag))
try:
    settings=termios.tcgetattr(fd)
    settings[0]=0;settings[1]=0;settings[2]=termios.CS8|termios.CREAD|termios.CLOCAL;settings[3]=0
    settings[4]=settings[5]=termios.B115200
    settings[6][termios.VMIN]=0;settings[6][termios.VTIME]=0
    termios.tcsetattr(fd,termios.TCSANOW,settings)
    modem(termios.TIOCMBIC,termios.TIOCM_DTR)
    modem(termios.TIOCMBIS,termios.TIOCM_RTS)
    time.sleep(.15)
    termios.tcflush(fd,termios.TCIFLUSH)
    modem(termios.TIOCMBIC,termios.TIOCM_RTS)
    deadline=time.monotonic()+12
    while time.monotonic()<deadline:
        if select.select([fd],[],[],.25)[0]:received.extend(os.read(fd,4096))
finally:os.close(fd)
text=received.decode('utf-8',errors='replace')
Path('build/validation/idle-midi/BB-001-boot.log').write_text(text)
print(text)
assert '[BOOT] Robot ID: 1' in text,'Robot boot ID not observed'
assert 'BB-001 profile=KS5002-v1 fw=bfcs-1.3.0-midi' in text,'Fleet profile not observed'
assert 'Identity conflict' not in text,'Stored robot identity conflicts'

assert "left=1995 center=1205 right=500 us" in text
assert "Startup centering commanded at 1205 us" in text
assert "Startup center wait complete at 1205 us" in text
assert text.count("[BOOT] Robot ID: 1")==1
