import os,sys,termios,time,select
from pathlib import Path
command=sys.argv[1]
assert command.startswith('SERVO ') and '\n' not in command and len(command)<48
port='/dev/ttyUSB0'
fd=os.open(port,os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
received=bytearray()
try:
 settings=termios.tcgetattr(fd)
 settings[0]=0;settings[1]=0;settings[2]=termios.CS8|termios.CREAD|termios.CLOCAL;settings[3]=0
 settings[4]=settings[5]=termios.B115200;settings[6][termios.VMIN]=0;settings[6][termios.VTIME]=0
 termios.tcsetattr(fd,termios.TCSANOW,settings)
 termios.tcflush(fd,termios.TCIFLUSH)
 os.write(fd,(command+'\n').encode('ascii'))
 until=time.monotonic()+float(sys.argv[2] if len(sys.argv)>2 else 2)
 while time.monotonic()<until:
  if select.select([fd],[],[],.1)[0]:received.extend(os.read(fd,4096))
finally:os.close(fd)
text=received.decode('utf-8',errors='replace')
with Path('build/validation/BB-001-servo-calibration-console.log').open('a') as log:log.write(command+'\n'+text+'\n')
print(text)
assert '[SERVO]' in text,'No servo response'
assert 'Command rejected' not in text,'Servo command rejected'
