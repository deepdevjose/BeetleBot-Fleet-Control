#!/usr/bin/env python3
"""Finite, heartbeat-protected USB wheel calibration. Standard library only."""
import argparse
import fcntl
import glob
import json
import math
import os
from pathlib import Path
import re
import secrets
import select
import termios
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

KINDS = {
    'turn_left_45': (-90, 90), 'turn_left_90': (-90, 90),
    'turn_right_45': (90, -90), 'turn_right_90': (90, -90),
    'forward': (80, 80), 'reverse': (-80, -80),
}


def serial_ports():
    ports = []
    for path in sorted(glob.glob('/dev/ttyUSB*') + glob.glob('/dev/ttyACM*')):
        product = ''
        for parent in (Path('/sys/class/tty') / Path(path).name / 'device').resolve().parents:
            if (parent / 'product').exists():
                product = (parent / 'product').read_text().strip()
                break
        ports.append({'path': path, 'label': Path(path).name + (' · ' + product if product else '')})
    return ports


def distance(value):
    if type(value) not in (int, float) or not math.isfinite(value) or not 0 < value <= 1000:
        raise ValueError('Introduce una distancia medida mayor que cero y hasta 1000 cm.')
    return value


class MotionBridge:
    def __init__(self):
        self.lock = threading.RLock()
        self.changed = threading.Condition(self.lock)
        self.fd = None
        self.port = ''
        self.instance = secrets.token_hex(8)
        self.revision = 0
        self.next_trial = 0
        self.reading = None
        self.expected = None
        self.completed = None
        self.trial_acknowledged = False
        self.trial_started = 0.0
        self.last_seen = self.browser_seen = 0.0
        self.last_ping = self.last_poll = 0.0
        self.buffer = b''
        self.error = ''
        self.stopping = threading.Event()
        self.worker = threading.Thread(target=self._read_loop, daemon=True)
        self.worker.start()

    def state(self):
        with self.lock:
            return {
                'instance': self.instance, 'revision': self.revision,
                'connected': self.fd is not None and self.reading is not None,
                'port': self.port, 'reading': dict(self.reading) if self.reading else None,
                'running': self.expected is not None,
                'completed': dict(self.completed) if self.completed else None,
                'error': self.error,
                'age_ms': round((time.monotonic() - self.last_seen) * 1000) if self.last_seen else None,
            }

    def _check(self, revision):
        if self.fd is None or self.reading is None:
            raise ValueError('Conecta primero el USB del robot.')
        if type(revision) is not int or revision != self.revision:
            raise ValueError('La conexión o la prueba cambió. Actualiza el estado.')

    def connect(self, port):
        if port not in [p['path'] for p in serial_ports()]:
            raise ValueError('Selecciona un puerto USB de la lista.')
        with self.changed:
            self._stop('USB reconectado')
            self._close_port()
            try:
                self.fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
                fcntl.ioctl(self.fd, termios.TIOCEXCL)
                settings = termios.tcgetattr(self.fd)
                settings[0] = settings[1] = settings[3] = 0
                settings[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
                settings[4] = settings[5] = termios.B115200
                settings[6][termios.VMIN] = settings[6][termios.VTIME] = 0
                termios.tcsetattr(self.fd, termios.TCSANOW, settings)
                termios.tcflush(self.fd, termios.TCIFLUSH)
                self.port = port
                self.error = ''
                self._write('MOTION STATUS')
                deadline = time.monotonic() + 3
                while self.reading is None and self.fd is not None:
                    remaining = deadline - time.monotonic()
                    if remaining <= 0:
                        break
                    self.changed.wait(remaining)
                if self.reading is None:
                    raise ValueError('No respondió MOTION STATUS con ID y MAC. Selecciona un robot con el firmware de calibración, no el gateway.')
                self.next_trial = self.reading['trial']
                if self.reading['active']:
                    self._write('MOTION STOP')
                    raise ValueError('El robot tenía una prueba activa. Se solicitó STOP; vuelve a conectar.')
            except Exception as error:
                self.error = str(error)
                self._close_port()
                raise
            return self.state()

    def run(self, kind, duration_ms, revision, desired_cm=None):
        if type(kind) is not str or kind not in KINDS or type(duration_ms) is not int or not 100 <= duration_ms <= 5000:
            raise ValueError('Elige una prueba y una duración entera de 100 a 5000 ms.')
        if kind in ('forward', 'reverse'):
            desired_cm = distance(desired_cm)
        with self.changed:
            self._check(revision)
            if self.expected or self.reading['active']:
                raise ValueError('Espera a que termine la prueba o pulsa STOP.')
            if time.monotonic() - self.last_seen > .35:
                raise ValueError('El robot no tiene una lectura reciente. Comprueba el USB.')
            self.next_trial = self.next_trial % 0xffffffff + 1
            trial = self.next_trial
            left, right = KINDS[kind]
            self.completed = None
            self.error = ''
            self.expected = {
                'trial': trial, 'kind': kind, 'duration_ms': duration_ms,
                'desired_cm': desired_cm, 'left': left, 'right': right,
                'id': self.reading['id'], 'mac': self.reading['mac'],
                'revision': self.revision,
            }
            self.trial_acknowledged = False
            self.trial_started = self.browser_seen = time.monotonic()
            self.last_ping = 0
            self._write('MOTION RUN {} {} {} {}'.format(trial, left, right, duration_ms))
            deadline = time.monotonic() + .8
            while self.fd is not None:
                if self.reading and self.reading['trial'] == trial:
                    if ((self.reading['active'] and self.expected and self.expected['trial'] == trial) or
                            (self.reading['result'] == 'DONE' and self.completed and self.completed['trial'] == trial)):
                        return self.state()
                    raise ValueError('El robot rechazó o interrumpió la prueba: ' + self.reading['result'])
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    self._stop('El robot no confirmó el inicio de la prueba.')
                    raise ValueError(self.error)
                self.changed.wait(remaining)
            raise ValueError('Se perdió el USB al iniciar.')

    def heartbeat(self, trial, revision):
        with self.lock:
            self._check(revision)
            if type(trial) is not int or not self.expected or self.expected['trial'] != trial:
                raise ValueError('La prueba ya terminó o fue detenida.')
            self.browser_seen = time.monotonic()
            return self.state()

    def measure(self, trial, revision, confirmed, actual_cm=None):
        with self.lock:
            self._check(revision)
            if confirmed is not True or type(trial) is not int or not self.completed or self.completed['trial'] != trial:
                raise ValueError('Solo puedes guardar una prueba terminada con DONE y confirmada visualmente.')
            if self.completed['revision'] != revision or self.completed['mac'] != self.reading['mac']:
                raise ValueError('La placa cambió desde la prueba.')
            if self.reading['active'] or self.reading['trial'] != trial or self.reading['result'] != 'DONE':
                raise ValueError('El último estado del robot ya no confirma ese ensayo DONE.')
            result = dict(self.completed)
            if result['kind'] in ('forward', 'reverse'):
                result['measured_cm'] = distance(actual_cm)
            result['confirmed_visually'] = True
            result['source'] = 'user_measured'
            return result

    def stop(self):
        with self.changed:
            self._stop('Prueba detenida desde el calibrador.')
            return self.state()

    def disconnect(self):
        with self.changed:
            try:
                self._stop('USB desconectado desde el calibrador.')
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

    def _stop(self, reason):
        if self.fd is not None:
            self._write('MOTION STOP')
        self.expected = self.completed = None
        self.trial_acknowledged = False
        self.browser_seen = 0
        self.revision += 1
        self.error = reason if self.fd is not None else ''
        self.changed.notify_all()

    def _write(self, command):
        data = (command + '\n').encode('ascii')
        deadline = time.monotonic() + .3
        while data:
            if time.monotonic() >= deadline:
                raise OSError('El USB no permite enviar la orden.')
            if select.select([], [self.fd], [], .03)[1]:
                n = os.write(self.fd, data)
                if n <= 0:
                    raise OSError('Se perdió el USB.')
                data = data[n:]

    def _close_port(self):
        if self.fd is not None:
            try:
                fcntl.ioctl(self.fd, termios.TIOCNXCL)
            except OSError:
                pass
            os.close(self.fd)
        self.fd = None
        self.port = ''
        self.reading = self.expected = self.completed = None
        self.trial_acknowledged = False
        self.last_seen = self.browser_seen = 0
        self.buffer = b''
        self.revision += 1
        self.changed.notify_all()

    def _line(self, line):
        if not line.startswith('[MOTION] '):
            return
        values = dict(re.findall(r'(\w+)=([^\s]+)', line))
        try:
            reading = {k: int(values[k]) for k in ('id', 'active', 'trial', 'elapsed_ms', 'duration_ms', 'left', 'right')}
            mac = values['mac'].lower()
            result = values['result']
            if not 1 <= reading['id'] <= 4 or reading['active'] not in (0, 1):
                return
            if not re.fullmatch(r'(?:[0-9a-f]{2}:){5}[0-9a-f]{2}', mac) or mac in ('00:00:00:00:00:00', 'ff:ff:ff:ff:ff:ff'):
                return
            if not 0 <= reading['trial'] <= 0xffffffff or not 0 <= reading['duration_ms'] <= 5000 or not 0 <= reading['elapsed_ms'] <= 10000:
                return
            if not -160 <= reading['left'] <= 160 or not -160 <= reading['right'] <= 160 or not re.fullmatch('[A-Z_]{1,32}', result):
                return
        except (ValueError, KeyError):
            return
        if self.reading and (mac != self.reading['mac'] or reading['id'] != self.reading['id']):
            self._stop('Cambió la identidad del robot; vuelve a conectar.')
            self._close_port()
            return
        reading.update(mac=mac, result=result, active=bool(reading['active']))
        self.reading = reading
        self.last_seen = time.monotonic()
        expected = self.expected
        if expected and self.trial_acknowledged and reading['trial'] != expected['trial']:
            self._stop('La prueba cambió o el robot se reinició; ensayo detenido.')
            expected = None
        if expected and reading['trial'] == expected['trial'] and (
                reading['left'] != expected['left'] or reading['right'] != expected['right'] or
                reading['duration_ms'] != expected['duration_ms']):
            self._stop('La respuesta del robot no coincide con el movimiento y tiempo solicitados.')
            expected = None
        if self.completed and (reading['trial'] != self.completed['trial'] or reading['result'] != 'DONE' or reading['active']):
            self.completed = None
        if expected and reading['trial'] == expected['trial'] and not reading['active']:
            if result == 'DONE' and reading['duration_ms'] == expected['duration_ms'] and reading['elapsed_ms'] > 0:
                self.completed = dict(expected, elapsed_ms=reading['elapsed_ms'], result=result)
            else:
                self.completed = None
                self.error = 'Prueba interrumpida: ' + result
            self.expected = None
        elif expected and reading['trial'] == expected['trial']:
            self.trial_acknowledged = True
        self.changed.notify_all()

    def _read_loop(self):
        while not self.stopping.wait(.015):
            with self.changed:
                if self.fd is None:
                    continue
                try:
                    now = time.monotonic()
                    if self.expected:
                        if now - self.trial_started > self.expected['duration_ms'] / 1000 + .8:
                            self._stop('El robot no confirmó el final del ensayo; prueba detenida.')
                        elif now - self.browser_seen > .35:
                            self._stop('Se perdió la señal del navegador; prueba detenida.')
                        elif self.last_seen and now - self.last_seen > .35:
                            self._stop('Se perdió la respuesta del robot; prueba detenida.')
                        elif now - self.last_ping >= .1:
                            self._write('MOTION PING ' + str(self.expected['trial']))
                            self.last_ping = now
                    if now - self.last_poll >= .1:
                        self._write('MOTION STATUS')
                        self.last_poll = now
                    if select.select([self.fd], [], [], 0)[0]:
                        data = os.read(self.fd, 4096)
                        if not data:
                            raise OSError('Se desconectó el USB del robot.')
                        self.buffer += data
                        while b'\n' in self.buffer and self.fd is not None:
                            line, self.buffer = self.buffer.split(b'\n', 1)
                            self._line(line.decode('ascii', errors='replace').strip())
                        if len(self.buffer) > 4096:
                            self.buffer = b''
                    if self.last_seen and now - self.last_seen > 2:
                        raise OSError('El robot dejó de responder por USB.')
                except (OSError, ValueError) as error:
                    self.error = str(error)
                    try:
                        self._stop(self.error)
                    except OSError:
                        pass
                    self._close_port()


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def reply(self, value, status=200):
        body = json.dumps(value, ensure_ascii=False).encode()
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
        allowed = {'http://127.0.0.1:' + str(self.server.server_port), 'http://localhost:' + str(self.server.server_port)}
        if self.headers.get('Origin') not in allowed or self.headers.get('Content-Type') != 'application/json':
            return self.reply({'error': 'Abre la herramienta desde su dirección local.'}, 403)
        try:
            length = int(self.headers.get('Content-Length', '0'))
            if not 0 < length <= 1024:
                raise ValueError('Solicitud no válida.')
            data = json.loads(self.rfile.read(length))
            if not isinstance(data, dict):
                raise ValueError('Solicitud no válida.')
            bridge = self.server.bridge
            if self.path == '/api/connect':
                result = bridge.connect(data.get('port'))
            elif self.path == '/api/run':
                result = bridge.run(data.get('kind'), data.get('duration_ms'), data.get('revision'), data.get('desired_cm'))
            elif self.path == '/api/heartbeat':
                result = bridge.heartbeat(data.get('trial'), data.get('revision'))
            elif self.path == '/api/measure':
                result = bridge.measure(data.get('trial'), data.get('revision'), data.get('confirmed'), data.get('actual_cm'))
            elif self.path == '/api/stop':
                result = bridge.stop()
            elif self.path == '/api/disconnect':
                result = bridge.disconnect()
            else:
                return self.reply({'error': 'No encontrado.'}, 404)
            return self.reply(result)
        except (ValueError, OSError) as error:
            return self.reply({'error': str(error)}, 400)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--listen', type=int, default=8790)
    parser.add_argument('--open', action='store_true')
    args = parser.parse_args()
    server = ThreadingHTTPServer(('127.0.0.1', args.listen), Handler)
    server.bridge = MotionBridge()
    url = 'http://127.0.0.1:' + str(server.server_port) + '/'
    print('Calibrador de movimiento disponible en ' + url, flush=True)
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
