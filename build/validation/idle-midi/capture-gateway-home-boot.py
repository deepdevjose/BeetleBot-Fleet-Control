import os,termios,fcntl,struct,time,select
from pathlib import Path
fd=os.open('/dev/ttyACM0',os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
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
Path('build/validation/idle-midi/gateway-boot.log').write_text(text)
print(text)
assert 'gateway-1.4.0-midi ready' in text, 'Gateway did not become ready'
assert 'PSRAM=8388608' in text, 'PSRAM not detected'
assert 'Initialization fault' not in text
