import os,termios,select,time,fcntl,array,sys
from pathlib import Path
number=int(sys.argv[1]);expected_mac=sys.argv[2].upper();symbol={1:'I',2:'O',3:'T',4:None}[number]
fd=os.open('/dev/serial/by-id/usb-Silicon_Labs_CP2102_USB_to_UART_Bridge_Controller_0001-if00-port0',os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
try:
 a=termios.tcgetattr(fd);a[0]=0;a[1]=0;a[2]=termios.CS8|termios.CREAD|termios.CLOCAL;a[3]=0;a[4]=termios.B115200;a[5]=termios.B115200;a[6][termios.VMIN]=0;a[6][termios.VTIME]=0;termios.tcsetattr(fd,termios.TCSANOW,a)
 fcntl.ioctl(fd,termios.TIOCMBIC,array.array('i',[termios.TIOCM_DTR]));fcntl.ioctl(fd,termios.TIOCMBIS,array.array('i',[termios.TIOCM_RTS]));time.sleep(.15);termios.tcflush(fd,termios.TCIFLUSH);fcntl.ioctl(fd,termios.TIOCMBIC,array.array('i',[termios.TIOCM_RTS]))
 data=b'';start=time.monotonic();asked=False
 while time.monotonic()-start<9:
  if not asked and time.monotonic()-start>3:os.write(fd,b'MOTION STATUS\nROBOT STATUS\nSERVO STATUS\n');asked=True
  if select.select([fd],[],[],.15)[0]:data+=os.read(fd,8192)
 text=data.decode(errors='replace');Path(__file__).with_name(f'BB-{number:03}-boot.log').write_text(text)
 for line in text.splitlines():
  if any(mark in line for mark in ('[BOOT]','[FLEET]','[MOTION]','[ROBOT]','[SERVO]')):print(line)
 if symbol:assert f'Startup symbol: {symbol} (fixed on each boot)' in text
 assert 'bfcs-1.6.0-motion' in text
 assert f'[MOTION] id={number} mac={expected_mac} active=0' in text
 assert 'left_pwm=0' in text and 'right_pwm=0' in text
 print(f'PASS: BB-{number:03} identity, motion firmware and wheels inactive.')
finally:os.close(fd)
