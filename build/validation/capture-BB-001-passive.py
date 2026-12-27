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
    deadline=time.monotonic()+20
    while time.monotonic()<deadline:
        if select.select([fd],[],[],.25)[0]:received.extend(os.read(fd,4096))
finally:os.close(fd)
text=received.decode('utf-8',errors='replace')
Path('build/validation/BB-001-passive-serial.log').write_text(text)
print(text)
