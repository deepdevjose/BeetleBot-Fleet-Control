#!/usr/bin/env python3
"""Local USB slider for the existing BFCS SERVO console. Standard library only."""
import argparse
import fcntl
import glob
import json
import os
from pathlib import Path
import re
import select
import secrets
import threading
import time
import termios
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer


def serial_ports():
    result = []
    for name in sorted(glob.glob('/dev/ttyUSB*') + glob.glob('/dev/ttyACM*')):
        description = ''
        device = Path('/sys/class/tty') / Path(name).name / 'device'
        for parent in device.resolve().parents:
            if (parent / 'product').exists():
                description = (parent / 'product').read_text().strip()
                break
        result.append({'path': name, 'label': Path(name).name + (' · ' + description if description else '')})
    return result


class ServoBridge:
    def __init__(self):
        self.lock = threading.RLock()
        self.changed = threading.Condition(self.lock)
        self.fd = None
        self.instance = secrets.token_hex(8)
        self.revision = 0
        self.port = ''
        self.current = None
        self.target = None
        self.output = False
        self.pulse_available = False
        self.disabled = False
        self.stable_since = time.monotonic()
        self.last_seen = 0.0
        self.error = ''
        self.buffer = b''
        self.stopping = threading.Event()
        self.worker = threading.Thread(target=self._read_loop, daemon=True)
        self.worker.start()

    def state(self):
        with self.lock:
            return {'instance': self.instance, 'revision': self.revision,
                    'connected': self.fd is not None and self.current is not None,
                    'port': self.port, 'current_us': self.current, 'target_us': self.target,
                    'output_enabled': self.output, 'error': self.error,
                    'pulse_available': self.pulse_available,
                    'stable': self.current is not None and time.monotonic() - self.stable_since >= .35,
                    'age_ms': round((time.monotonic() - self.last_seen) * 1000) if self.last_seen else None}

    def connect(self, port):
        if port not in [item['path'] for item in serial_ports()]:
            raise ValueError('Selecciona un puerto USB de la lista.')
        with self.changed:
            self._close_port()
            try:
                fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
                self.fd = fd
                fcntl.ioctl(fd, termios.TIOCEXCL)
                settings = termios.tcgetattr(fd)
                settings[0] = settings[1] = settings[3] = 0
                settings[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
                settings[4] = settings[5] = termios.B115200
                settings[6][termios.VMIN] = settings[6][termios.VTIME] = 0
                termios.tcsetattr(fd, termios.TCSANOW, settings)
                termios.tcflush(fd, termios.TCIFLUSH)
                self.port = port
                self.error = ''
                self._write('SERVO STATUS')
                deadline = time.monotonic() + 3
                while self.current is None and self.fd is not None:
                    remaining = deadline - time.monotonic()
                    if remaining <= 0:
                        break
                    self.changed.wait(remaining)
                if self.current is None:
                    raise ValueError('El puerto no respondió a SERVO STATUS. Selecciona el USB del robot.')
                self.target = self.current
            except Exception as error:
                self.error = str(error)
                self._close_port()
                raise
            return self.state()

    def pulse(self, value, revision):
        if type(value) is not int or not 500 <= value <= 2500:
            raise ValueError('El pulso debe ser un entero entre 500 y 2500 µs.')
        with self.lock:
            if self.fd is None or self.current is None:
                raise ValueError('Conecta primero el USB del robot.')
            if type(revision) is not int or revision != self.revision:
                raise ValueError('La conexión cambió. Vuelve a mover el control.')
            self._write(f'SERVO PULSE {value}')
            self.target = value
            self.disabled = False
            self.stable_since = time.monotonic()
            return self.state()

    def off(self):
        with self.lock:
            self.revision += 1  # Reject delayed slider requests after OFF.
            self.disabled = True
            self.stable_since = time.monotonic()
            if self.fd is not None:
                self._write('SERVO OFF')
            self.target = self.current
            self.output = False
            return self.state()

    def disconnect(self):
        with self.lock:
            try:
                self.off()
            finally:
                self._close_port()
            return self.state()

    def close(self):
        try:
            self.disconnect()
        except OSError:
            pass
        self.stopping.set()
        self.worker.join(timeout=1)

    def _write(self, command):
        # Only these three commands are used. Calibration is not saved on the robot.
        data = (command + '\n').encode('ascii')
        deadline = time.monotonic() + .5
        while data:
            if time.monotonic() >= deadline:
                raise OSError('El puerto USB no permite enviar la orden.')
            if select.select([], [self.fd], [], .05)[1]:
                written = os.write(self.fd, data)
                if written <= 0:
                    raise OSError('Se perdió la conexión USB.')
                data = data[written:]

    def _close_port(self):
        if self.fd is not None:
            try:
                fcntl.ioctl(self.fd, termios.TIOCNXCL)
            except OSError:
                pass
            os.close(self.fd)
        self.fd = None
        self.revision += 1
        self.port = ''
        self.current = self.target = None
        self.output = False
        self.pulse_available = False
        self.disabled = False
        self.stable_since = time.monotonic()
        self.last_seen = 0
        self.buffer = b''
        self.changed.notify_all()

    def _line(self, line):
        if not line.startswith('[SERVO] center='):
            return
        values = dict(re.findall(r'(\w+)=(-?\d+)', line))
        if 'current' not in values or 'output' not in values:
            return
        current = int(values['current'])
        if not 500 <= current <= 2500 or values['output'] not in ('0', '1'):
            return
        if self.current != current:
            self.stable_since = time.monotonic()
        self.current = current
        if self.disabled:
            self.target = current
        self.output = values['output'] == '1'
        if self.output:
            self.pulse_available = True
        self.last_seen = time.monotonic()
        self.changed.notify_all()

    def _read_loop(self):
        last_poll = 0.0
        while not self.stopping.wait(.03):
            with self.changed:
                if self.fd is None:
                    continue
                try:
                    if time.monotonic() - last_poll >= .25:
                        self._write('SERVO STATUS')
                        last_poll = time.monotonic()
                    if select.select([self.fd], [], [], 0)[0]:
                        data = os.read(self.fd, 4096)
                        if not data:
                            raise OSError('Se desconectó el USB del robot.')
                        self.buffer += data
                        while b'\n' in self.buffer:
                            line, self.buffer = self.buffer.split(b'\n', 1)
                            self._line(line.decode('ascii', errors='replace').strip())
                        if len(self.buffer) > 4096:
                            self.buffer = b''
                    if self.last_seen and time.monotonic() - self.last_seen > 3:
                        raise OSError('El robot dejó de responder por USB.')
                except (OSError, ValueError) as error:
                    self.error = str(error)
                    self._close_port()


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def reply(self, value, status=200):
        body = json.dumps(value, ensure_ascii=False).encode('utf-8')
        self.send_response(status)
        self.send_header('Content-Type', 'application/json; charset=utf-8')
        self.send_header('Cache-Control', 'no-store')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if self.path == '/api/state':
            return self.reply(self.server.bridge.state())
        if self.path == '/api/ports':
            return self.reply(serial_ports())
        if self.path != '/':
            return self.reply({'error': 'No encontrado.'}, 404)
        body = Path(__file__).with_name('index.html').read_bytes()
        self.send_response(200)
        self.send_header('Content-Type', 'text/html; charset=utf-8')
        self.send_header('Cache-Control', 'no-store')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_POST(self):
        allowed = {f'http://127.0.0.1:{self.server.server_port}', f'http://localhost:{self.server.server_port}'}
        if self.headers.get('Origin') not in allowed or self.headers.get('Content-Type') != 'application/json':
            return self.reply({'error': 'Abre el calibrador desde su dirección local.'}, 403)
        try:
            length = int(self.headers.get('Content-Length', '0'))
            if not 0 < length <= 256:
                raise ValueError('Solicitud no válida.')
            data = json.loads(self.rfile.read(length))
            if not isinstance(data, dict):
                raise ValueError('Solicitud no válida.')
            bridge = self.server.bridge
            if self.path == '/api/connect':
                result = bridge.connect(data.get('port'))
            elif self.path == '/api/pulse':
                result = bridge.pulse(data.get('pulse_us'), data.get('revision'))
            elif self.path == '/api/off':
                result = bridge.off()
            elif self.path == '/api/disconnect':
                result = bridge.disconnect()
            else:
                return self.reply({'error': 'No encontrado.'}, 404)
            self.reply(result)
        except (ValueError, OSError) as error:
            self.reply({'error': str(error)}, 400)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--listen', type=int, default=8788)
    parser.add_argument('--open', action='store_true', help='Abrir el calibrador en el navegador')
    args = parser.parse_args()
    server = ThreadingHTTPServer(('127.0.0.1', args.listen), Handler)
    server.bridge = ServoBridge()
    url = f'http://127.0.0.1:{server.server_port}/'
    print(f'Calibrador del servo disponible en {url}', flush=True)
    if args.open:
        import webbrowser
        webbrowser.open(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.bridge.close()
        server.server_close()


if __name__ == '__main__':
    main()
