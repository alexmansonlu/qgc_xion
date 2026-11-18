#!/usr/bin/env python3
"""Fake Avix gimbal for testing XionGCS without the real hardware.

Listens on UDP and TCP at the same port, prints every frame XionGCS sends
(0x31 follow nose, 0x32 velocity, 0x3A camera) and sends the gimbal status
(0xF0, the heartbeat) at 10 Hz: over TCP to the connected client, over UDP to
--gcs (default 127.0.0.1, same port) and to whoever sent it something last.

Usage, XionGCS on this PC (the default):
  ./fake_gimbal.py --quiet-velocity
  In XionGCS: Application Settings > Avix Gimbal, IP address 127.0.0.2
  (127.0.0.2, not .1: XionGCS uses the same UDP port number on its side, so the
  two need different addresses on one PC.)

Usage, XionGCS on another PC:
  ./fake_gimbal.py --bind 0.0.0.0 --gcs <XionGCS PC address>
"""
import argparse
import select
import socket
import struct
import time

HEADER = b"\xAB\xCD"
PC, GIMBAL = 0xA0, 0x01


def checksum(buf):
    return sum(buf) & 0xFF


class Gimbal:
    def __init__(self, quiet_velocity):
        self.quiet_velocity = quiet_velocity
        self.follow = False
        self.yaw = self.pitch = 0.0
        self.yaw_rate = self.pitch_rate = 0.0
        self.zoom = 1.0
        self.zoom_dir = 0
        self.seq = 0
        self.last = time.time()
        self.last_velocity = None

    def step(self):
        now = time.time()
        dt, self.last = now - self.last, now
        self.yaw = (self.yaw + self.yaw_rate * dt + 180) % 360 - 180
        self.pitch = min(max(self.pitch + self.pitch_rate * dt, -90), 90)
        self.zoom = min(max(self.zoom + self.zoom_dir * 4.0 * dt, 1.0), 30.0)

    def status_frame(self):
        flags = 0x0F | (0x10 if self.follow else 0)
        data = struct.pack("<fffhhffiiBB", 0.0, self.pitch, self.yaw, int(self.zoom * 10), 10,
                           0.0, 0.0, 0, 0, 10, flags)
        self.seq = (self.seq + 1) & 0xFF
        body = HEADER + bytes([0x01, GIMBAL, PC, self.seq, len(data), 0xF0]) + data
        return body + bytes([checksum(body)])

    def handle(self, msg_id, data):
        if msg_id == 0x31 and len(data) >= 1:
            self.follow = bool(data[0])
            print(f"  <- 0x31 follow aircraft nose: {'ON' if self.follow else 'OFF'}")
        elif msg_id == 0x32 and len(data) >= 9:
            yaw, pitch = struct.unpack("<ff", data[:8])
            self.yaw_rate, self.pitch_rate = yaw, pitch
            key = (yaw, pitch, data[8])
            if not self.quiet_velocity or key != self.last_velocity:
                print(f"  <- 0x32 velocity yaw {yaw:+.1f} pitch {pitch:+.1f} deg/s, flags 0x{data[8]:02X}")
            self.last_velocity = key
        elif msg_id == 0x3A and len(data) >= 4:
            if data[0] == 0:
                self.zoom_dir = {0: 0, 1: 1, 2: -1}.get(data[1], 0)
                print(f"  <- 0x3A zoom {['STOP', 'IN', 'OUT'][data[1]] if data[1] < 3 else data[1]}")
            else:
                print(f"  <- 0x3A camera mode {data[0]} data {data.hex()}")
        else:
            print(f"  <- 0x{msg_id:02X} data {data.hex()}")


def parse(buf, gimbal):
    """Takes complete frames out of buf, returns what is left."""
    while True:
        i = buf.find(HEADER)
        if i < 0:
            return buf[-1:] if buf.endswith(b"\xAB") else b""
        buf = buf[i:]
        if len(buf) < 9:
            return buf
        size = 9 + buf[6]
        if len(buf) < size:
            return buf
        if checksum(buf[:size - 1]) == buf[size - 1]:
            gimbal.handle(buf[7], buf[8:8 + buf[6]])
            buf = buf[size:]
        else:
            print("  <- bad checksum, skipped")
            buf = buf[2:]


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--port", type=int, default=1049, help="UDP and TCP port (default %(default)s)")
    parser.add_argument("--bind", default="127.0.0.2", help="address to listen on (default %(default)s)")
    parser.add_argument("--gcs", default="127.0.0.1", help="where XionGCS is: the UDP heartbeat goes to this address, same port (default %(default)s)")
    parser.add_argument("--quiet-velocity", action="store_true", help="print a velocity command only when it changes")
    parser.add_argument("--no-status", action="store_true", help="never send the 0xF0 status back")
    args = parser.parse_args()

    udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    udp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    udp.bind((args.bind, args.port))
    tcp = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    tcp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    tcp.bind((args.bind, args.port))
    tcp.listen(1)

    gimbal = Gimbal(args.quiet_velocity)
    udp_peer = None
    client, client_buf = None, b""
    next_status = 0.0
    print(f"Fake Avix gimbal on {args.bind}, UDP and TCP port {args.port}; UDP heartbeat to {args.gcs}:{args.port}. Ctrl+C to stop.")

    try:
        while True:
            readable, _, _ = select.select([s for s in (udp, tcp, client) if s], [], [], 0.02)
            for sock in readable:
                if sock is udp:
                    try:
                        data, peer = udp.recvfrom(4096)
                    except ConnectionRefusedError:
                        # A heartbeat bounced: XionGCS is not running (yet)
                        udp_peer = None
                        continue
                    if peer != udp_peer:
                        print(f"UDP: talking to {peer[0]}:{peer[1]}")
                    udp_peer = peer
                    parse(data, gimbal)
                elif sock is tcp:
                    if client:
                        client.close()
                    client, peer = tcp.accept()
                    client_buf = b""
                    print(f"TCP: {peer[0]}:{peer[1]} connected")
                else:
                    try:
                        data = client.recv(4096)
                    except OSError:
                        data = b""
                    if not data:
                        print("TCP: client disconnected")
                        client.close()
                        client = None
                    else:
                        client_buf = parse(client_buf + data, gimbal)

            gimbal.step()
            now = time.time()
            if now >= next_status and not args.no_status:
                next_status = now + 0.1
                frame = gimbal.status_frame()
                if client:
                    try:
                        client.sendall(frame)
                    except OSError:
                        pass
                for peer in {(args.gcs, args.port), udp_peer} - {None}:
                    try:
                        udp.sendto(frame, peer)
                    except OSError:
                        pass
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
