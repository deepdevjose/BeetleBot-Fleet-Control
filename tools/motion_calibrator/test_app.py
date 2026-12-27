"""Protocol checks against pseudo-terminals only. Never moves physical hardware."""
import json
import os
import pty
import select
import threading
import time
import unittest
from unittest.mock import patch
from urllib.error import HTTPError
from urllib.request import Request, urlopen

import app


class FakeRobot:
    def __init__(self, valid=True):
        self.master, self.slave = pty.openpty()
        self.port = os.ttyname(self.slave)
        self.valid = valid
        self.commands = []
        self.trial = 400
        self.active = 0
        self.duration = self.elapsed = self.left = self.right = 0
        self.result = 'IDLE'
        self.started = self.ping = 0
        self.closing = threading.Event()
        self.worker = threading.Thread(target=self.run, daemon=True)
        self.worker.start()

    def status(self):
        if not self.valid:
            return b'[BFCS] gateway ready.\n'
        return ('[MOTION] id=3 mac=02:00:00:00:00:03 active={} trial={} elapsed_ms={} duration_ms={} left={} right={} result={}\n'.format(
            self.active, self.trial, self.elapsed, self.duration, self.left, self.right, self.result)).encode()

    def run(self):
        buffer = b''
        while not self.closing.wait(.005):
            now = time.monotonic()
            if self.active:
                self.elapsed = round((now - self.started) * 1000)
                if self.elapsed >= self.duration:
                    self.active = 0
                    self.result = 'DONE'
                    self.elapsed = self.duration + 3  # firmware can finish a few ms late
                elif now - self.ping > .5:
                    self.active = 0
                    self.result = 'WATCHDOG'
            if not select.select([self.master], [], [], .005)[0]:
                continue
            try:
                buffer += os.read(self.master, 4096)
            except OSError:
                return
            while b'\n' in buffer:
                raw, buffer = buffer.split(b'\n', 1)
                command = raw.decode().strip()
                self.commands.append(command)
                pieces = command.split()
                if pieces[:2] == ['MOTION', 'RUN']:
                    trial, left, right, duration = map(int, pieces[2:])
                    if trial > self.trial and not self.active:
                        self.trial, self.left, self.right, self.duration = trial, left, right, duration
                        self.elapsed = 0
                        self.active = 1
                        self.result = 'RUNNING'
                        self.started = self.ping = time.monotonic()
                elif pieces[:2] == ['MOTION', 'PING'] and int(pieces[2]) == self.trial:
                    self.ping = time.monotonic()
                elif command == 'MOTION STOP':
                    self.active = 0
                    self.result = 'STOPPED'
                elif command != 'MOTION STATUS':
                    continue
                os.write(self.master, self.status())

    def close(self):
        self.closing.set()
        self.worker.join(timeout=1)
        os.close(self.master)
        os.close(self.slave)


class MotionTests(unittest.TestCase):
    def setUp(self):
        self.robot = FakeRobot()
        self.ports = patch.object(app, 'serial_ports', return_value=[{'path': self.robot.port, 'label': 'Robot simulado'}])
        self.ports.start()
        self.bridge = app.MotionBridge()

    def tearDown(self):
        self.bridge.close()
        self.robot.close()
        self.ports.stop()

    def wait_for(self, predicate, seconds=2):
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            state = self.bridge.state()
            if predicate(state):
                return state
            time.sleep(.01)
        self.fail('El robot simulado no alcanzó el estado esperado: ' + repr(self.bridge.state()))

    def finish(self, state):
        trial = state['reading']['trial']
        revision = state['revision']
        deadline = time.monotonic() + 2
        while time.monotonic() < deadline:
            state = self.bridge.state()
            if state['completed']:
                return state
            if state['running']:
                self.bridge.heartbeat(trial, revision)
            time.sleep(.04)
        self.fail('No terminó el ensayo con latidos del navegador.')

    def test_connect_only_queries_identity_and_starts_from_firmware_trial(self):
        state = self.bridge.connect(self.robot.port)
        self.assertTrue(state['connected'])
        self.assertEqual(state['reading']['mac'], '02:00:00:00:00:03')
        self.assertEqual(set(self.robot.commands), {'MOTION STATUS'})
        active = self.bridge.run('turn_left_45', 180, state['revision'])
        self.assertEqual(active['reading']['trial'], 401)
        self.assertEqual((active['reading']['left'], active['reading']['right']), (-90, 90))
        self.finish(active)

    def test_done_and_visual_confirmation_required_and_actual_ms_exported(self):
        state = self.bridge.connect(self.robot.port)
        active = self.bridge.run('turn_right_90', 220, state['revision'])
        trial = active['reading']['trial']
        with self.assertRaises(ValueError):
            self.bridge.measure(trial, active['revision'], True)
        done = self.finish(active)
        with self.assertRaises(ValueError):
            self.bridge.measure(trial, done['revision'], False)
        sample = self.bridge.measure(trial, done['revision'], True)
        self.assertEqual(sample['elapsed_ms'], 223)
        self.assertEqual(sample['duration_ms'], 220)
        self.assertEqual(sample['source'], 'user_measured')
        self.assertEqual(sample['kind'], 'turn_right_90')

    def test_lost_browser_stops_and_stale_heartbeat_cannot_revive(self):
        state = self.bridge.connect(self.robot.port)
        active = self.bridge.run('turn_left_90', 1500, state['revision'])
        trial, revision = active['reading']['trial'], active['revision']
        stopped = self.wait_for(lambda s: not s['running'] and s['revision'] > revision and 'MOTION STOP' in self.robot.commands)
        self.assertIsNone(stopped['completed'])
        self.assertTrue(any(c == 'MOTION STOP' for c in self.robot.commands))
        index = max(i for i, c in enumerate(self.robot.commands) if c == 'MOTION STOP')
        time.sleep(.15)
        self.assertFalse(any(c.startswith('MOTION PING') for c in self.robot.commands[index + 1:]))
        with self.assertRaises(ValueError):
            self.bridge.heartbeat(trial, revision)
        with self.assertRaises(ValueError):
            self.bridge.measure(trial, stopped['revision'], True)

    def test_stop_disconnect_and_reconnect_preserve_trial_barrier(self):
        state = self.bridge.connect(self.robot.port)
        active = self.bridge.run('reverse', 1200, state['revision'], 20)
        stopped = self.bridge.stop()
        self.wait_for(lambda s: not s['reading']['active'])
        with self.assertRaises(ValueError):
            self.bridge.run('forward', 150, active['revision'], 10)
        self.bridge.disconnect()
        self.assertFalse(self.bridge.state()['connected'])
        reconnected = self.bridge.connect(self.robot.port)
        next_trial = self.bridge.run('forward', 150, reconnected['revision'], 10)
        self.assertEqual(next_trial['reading']['trial'], active['reading']['trial'] + 1)
        done = self.finish(next_trial)
        for value in (0, -1, True, '10', float('nan')):
            with self.assertRaises(ValueError):
                self.bridge.measure(done['reading']['trial'], done['revision'], True, value)
        sample = self.bridge.measure(done['reading']['trial'], done['revision'], True, 9.5)
        self.assertEqual(sample['measured_cm'], 9.5)
        self.assertEqual(sample['desired_cm'], 10)
        self.assertGreater(stopped['revision'], state['revision'])

    def test_invalid_parameters_and_foreign_identity_do_not_move(self):
        state = self.bridge.connect(self.robot.port)
        for duration in (99, 5001, True, 100.5, '100'):
            with self.assertRaises(ValueError):
                self.bridge.run('turn_left_45', duration, state['revision'])
        for kind in ('spin', {}, []):
            with self.assertRaises(ValueError):
                self.bridge.run(kind, 200, state['revision'])
        with self.assertRaises(ValueError):
            self.bridge.run('forward', 200, state['revision'], None)
        self.assertFalse(any(c.startswith('MOTION RUN') for c in self.robot.commands))
        with self.bridge.changed:
            self.bridge._line('[MOTION] id=4 mac=02:00:00:00:00:04 active=0 trial=5 elapsed_ms=0 duration_ms=0 left=0 right=0 result=IDLE')
        self.assertFalse(self.bridge.state()['connected'])

    def test_gateway_is_not_a_robot(self):
        self.robot.valid = False
        with self.assertRaisesRegex(ValueError, 'no el gateway'):
            self.bridge.connect(self.robot.port)
        self.assertFalse(any(c.startswith('MOTION RUN') for c in self.robot.commands))

    def test_firmware_trial_rewind_cancels_without_saving(self):
        state = self.bridge.connect(self.robot.port)
        active = self.bridge.run('turn_left_90', 1500, state['revision'])
        with self.bridge.changed:
            self.bridge._line('[MOTION] id=3 mac=02:00:00:00:00:03 active=0 trial=0 elapsed_ms=0 duration_ms=0 left=0 right=0 result=IDLE')
        stopped = self.bridge.state()
        self.assertFalse(stopped['running'])
        self.assertIsNone(stopped['completed'])
        self.assertGreater(stopped['revision'], active['revision'])

    def test_wrong_vector_or_duration_done_cannot_be_saved(self):
        for left, right, duration in ((80, 80, 1500), (-90, 90, 1400)):
            state = self.bridge.connect(self.robot.port)
            active = self.bridge.run('turn_left_90', 1500, state['revision'])
            trial = active['reading']['trial']
            with self.bridge.changed:
                self.bridge._line('[MOTION] id=3 mac=02:00:00:00:00:03 active=0 trial={} elapsed_ms=1503 duration_ms={} left={} right={} result=DONE'.format(trial, duration, left, right))
            stopped = self.bridge.state()
            self.assertFalse(stopped['running'])
            self.assertIsNone(stopped['completed'])
            with self.assertRaises(ValueError):
                self.bridge.measure(trial, stopped['revision'], True)
            self.wait_for(lambda s: not s['reading']['active'])

    def test_http_origin_guard_and_identity_only_connection(self):
        server = app.ThreadingHTTPServer(('127.0.0.1', 0), app.Handler)
        server.bridge = self.bridge
        worker = threading.Thread(target=server.serve_forever, daemon=True)
        worker.start()
        base = 'http://127.0.0.1:' + str(server.server_port)
        def post(path, data, origin=base):
            request = Request(base + path, data=json.dumps(data).encode(), headers={'Content-Type': 'application/json', 'Origin': origin})
            with urlopen(request, timeout=5) as response:
                return json.load(response)
        try:
            with urlopen(base) as response:
                html = response.read()
                self.assertIn(b'id="stop"', html)
                self.assertIn(b'BFCS-motion-calibration-v1', html)
            with self.assertRaises(HTTPError) as caught:
                post('/api/connect', {'port': self.robot.port}, 'https://example.com')
            self.assertEqual(caught.exception.code, 403)
            caught.exception.close()
            self.assertEqual(self.robot.commands, [])
            state = post('/api/connect', {'port': self.robot.port})
            self.assertTrue(state['connected'])
            self.assertEqual(set(self.robot.commands), {'MOTION STATUS'})
        finally:
            server.shutdown()
            server.server_close()
            worker.join(timeout=1)


if __name__ == '__main__':
    unittest.main(verbosity=2)
