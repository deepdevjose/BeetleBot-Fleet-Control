"""Protocol tests use a pseudo-terminal, never a physical robot."""
import json
import os
import pty
import select
import threading
import time
import unittest
from urllib.error import HTTPError
from urllib.request import Request, urlopen
from unittest.mock import patch

import app


class FakeRobot:
    def __init__(self):
        self.master, self.slave = pty.openpty()
        self.port = os.ttyname(self.slave)
        self.commands = []
        self.current = 827
        self.output = 0
        self.stop = threading.Event()
        self.worker = threading.Thread(target=self.run, daemon=True)
        self.worker.start()

    def run(self):
        buffer = b''
        while not self.stop.wait(.01):
            if not select.select([self.master], [], [], .05)[0]:
                continue
            buffer += os.read(self.master, 4096)
            while b'\n' in buffer:
                raw, buffer = buffer.split(b'\n', 1)
                command = raw.decode('ascii').strip()
                self.commands.append(command)
                if command.startswith('SERVO PULSE '):
                    self.current = int(command.rsplit(' ', 1)[1])
                    self.output = 1
                elif command == 'SERVO OFF':
                    self.output = 0
                elif command != 'SERVO STATUS':
                    continue
                status = f'[SERVO] center=1500 current={self.current} direction=1 output={self.output} saved=0 settled=0\r\n'
                os.write(self.master, status.encode())

    def close(self):
        self.stop.set()
        self.worker.join(timeout=1)
        os.close(self.master)
        os.close(self.slave)


class BridgeTests(unittest.TestCase):
    def setUp(self):
        self.robot = FakeRobot()
        self.ports = patch.object(app, 'serial_ports', return_value=[{'path': self.robot.port, 'label': 'Robot de prueba'}])
        self.ports.start()
        self.bridge = app.ServoBridge()

    def tearDown(self):
        self.bridge.close()
        self.robot.close()
        self.ports.stop()

    def wait_for(self, predicate):
        deadline = time.monotonic() + 2
        while time.monotonic() < deadline:
            state = self.bridge.state()
            if predicate(state):
                return state
            time.sleep(.02)
        self.fail('El dispositivo simulado no alcanzó el estado esperado.')

    def test_connection_queries_only_and_never_centers(self):
        state = self.bridge.connect(self.robot.port)
        self.assertEqual(state['current_us'], 827)
        self.assertFalse(state['output_enabled'])
        self.assertFalse(state['pulse_available'])
        self.wait_for(lambda s: s['stable'])
        self.assertTrue(self.robot.commands)
        self.assertEqual(set(self.robot.commands), {'SERVO STATUS'})

    def test_manual_pulse_bounds_and_off_cancel_delayed_commands(self):
        state = self.bridge.connect(self.robot.port)
        revision = state['revision']
        for value in (499, 2501, True, 700.5, '700'):
            with self.assertRaises(ValueError):
                self.bridge.pulse(value, revision)
        self.bridge.pulse(500, revision)
        self.wait_for(lambda s: s['current_us'] == 500 and s['output_enabled'])
        self.assertTrue(self.bridge.state()['pulse_available'])
        after_off = self.bridge.off()
        with self.assertRaises(ValueError):
            self.bridge.pulse(2500, revision)
        self.wait_for(lambda s: not s['output_enabled'] and s['stable'])
        self.assertNotIn('SERVO PULSE 2500', self.robot.commands)
        self.bridge.pulse(1200, after_off['revision'])
        self.wait_for(lambda s: s['current_us'] == 1200)
        self.assertTrue(all(command == 'SERVO STATUS' or command == 'SERVO OFF' or command.startswith('SERVO PULSE ') for command in self.robot.commands))

    def test_usb_loss_and_reconnection(self):
        state = self.bridge.connect(self.robot.port)
        old_revision = state['revision']
        with self.bridge.lock:
            self.bridge._close_port()
        self.assertFalse(self.bridge.state()['connected'])
        recovered = self.bridge.connect(self.robot.port)
        self.assertGreater(recovered['revision'], old_revision)
        self.assertEqual(recovered['current_us'], 827)
        self.assertEqual(set(self.robot.commands), {'SERVO STATUS'})

    def test_http_origin_guard_and_existing_console_protocol(self):
        server = app.ThreadingHTTPServer(('127.0.0.1', 0), app.Handler)
        server.bridge = self.bridge
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        base = f'http://127.0.0.1:{server.server_port}'
        def post(path, body, origin=base):
            request = Request(base + path, data=json.dumps(body).encode(), headers={'Content-Type': 'application/json', 'Origin': origin})
            with urlopen(request, timeout=5) as response:
                return json.load(response)
        try:
            with urlopen(base, timeout=2) as response:
                html = response.read()
                self.assertIn(b'id="slider"', html)
                self.assertIn(b'id="activate"', html)
            with self.assertRaises(HTTPError) as caught:
                post('/api/connect', {'port': self.robot.port}, 'https://example.com')
            self.assertEqual(caught.exception.code, 403)
            caught.exception.close()
            self.assertEqual(self.robot.commands, [])
            state = post('/api/connect', {'port': self.robot.port})
            post('/api/pulse', {'pulse_us': 900, 'revision': state['revision']})
            self.wait_for(lambda s: s['current_us'] == 900)
            post('/api/disconnect', {})
            self.assertFalse(self.bridge.state()['connected'])
            self.assertNotIn('SERVO SAVE', self.robot.commands)
        finally:
            server.shutdown()
            server.server_close()
            thread.join(timeout=1)


if __name__ == '__main__':
    unittest.main(verbosity=2)
