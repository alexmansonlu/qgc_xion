#!/usr/bin/env python3
"""Fake Xion ECM for testing XionGCS without the real hardware.

Speaks the dialect in ../mavlink/xion.xml over UDP:
  sends     HEARTBEAT 1 Hz, ECM_STATUS 10 Hz, ECM_OBJECT_DETECTIONS 15 Hz
            (detections only in detection mode, or in visual tracking once a
            box has been drawn)
  answers   MAV_CMD_USER_1 (31010)  p1 = mode 0-4
            MAV_CMD_USER_2 (31011)  p1 = target track id, -1 = clear
            MAV_CMD_USER_3 (31012)  p1 = engage 0 off / 1 recover / 2 follow
            MAV_CMD_CAMERA_TRACK_RECTANGLE (2005)  p1-p4 = box corners 0-1

Usage:
  pip install pymavlink lxml
  ./fake_ecm.py                       # sends to XionGCS on this PC, UDP 14550
  ./fake_ecm.py --gcs 192.168.1.20:14550 --sysid 1 --compid 191

How the real ECM behaves in the details (what it does with the target when the
mode changes, when it refuses a command) is a guess here.
"""
import argparse
import importlib.util
import math
import os
import shutil
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
XION_XML = os.path.join(HERE, "..", "mavlink", "xion.xml")

MODE_NAMES = {0: "IDLE", 1: "DETECTION", 2: "GIMBAL_TRACKING", 3: "DRONE_FOLLOWING", 4: "VISUAL_TRACKING"}
ENGAGE_NAMES = {0: "OFF", 1: "RECOVERY", 2: "FOLLOW"}
VISUAL_TRACK_ID = 900


def load_dialect():
    """Generates the Python module for xion.xml (takes a few seconds) and imports it."""
    import pymavlink
    from pymavlink.generator import mavgen

    tmp = tempfile.mkdtemp(prefix="fake_ecm_")
    try:
        defs = os.path.join(os.path.dirname(pymavlink.__file__), "dialects", "v20")
        for name in os.listdir(defs):
            if name.endswith(".xml"):
                shutil.copy(os.path.join(defs, name), tmp)
        shutil.copy(XION_XML, tmp)

        class Opts:
            output = os.path.join(tmp, "xion_dialect")
            language = "Python3"
            wire_protocol = "2.0"
            validate = False
            strict_units = False
            error_limit = 200

        stdout = sys.stdout
        sys.stdout = open(os.devnull, "w")
        try:
            ok = mavgen.mavgen(Opts, [os.path.join(tmp, "xion.xml")])
        finally:
            sys.stdout.close()
            sys.stdout = stdout
        if not ok:
            sys.exit("mavgen failed for " + XION_XML)

        spec = importlib.util.spec_from_file_location("xion_dialect", Opts.output + ".py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        return module
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


class FakeEcm:
    def __init__(self, mav_module, link, mav):
        self.m = mav_module
        self.link = link
        self.mav = mav
        self.mode = 0
        self.target_id = -1
        self.engage = 0
        self.visual_box = None      # (x0, y0, x1, y1), 0-1
        self.frame_id = 0
        self.start = time.time()

    # ---- what the camera "sees" -------------------------------------------
    def detections(self):
        """List of (track_id, class_id, confidence, x, y, w, h), coordinates 0-1."""
        t = time.time() - self.start
        if self.mode == 1:
            return [
                (11, 0, 91, 0.10 + 0.25 * (0.5 + 0.5 * math.sin(t * 0.5)), 0.45, 0.06, 0.22),
                (12, 2, 84, 0.55 + 0.10 * math.sin(t * 0.3), 0.60 + 0.05 * math.cos(t * 0.4), 0.18, 0.14),
                (13, 8, 67, 0.70, 0.15 + 0.10 * (0.5 + 0.5 * math.sin(t * 0.7)), 0.14, 0.08),
                (14, 0, 55, 0.35, 0.20, 0.05, 0.18),
            ]
        if self.mode == 4 and self.visual_box:
            x0, y0, x1, y1 = self.visual_box
            dx = 0.02 * math.sin(t)
            return [(VISUAL_TRACK_ID, 255, 100, min(max(x0 + dx, 0.0), 1.0), y0, x1 - x0, y1 - y0)]
        return []

    def tracker(self):
        if self.mode == 1:
            return 1
        if self.mode == 4 and self.visual_box:
            return 2
        return 0

    # ---- outgoing ----------------------------------------------------------
    def send_status(self):
        self.mav.ecm_status_send(self.target_id, self.mode, self.tracker(), 0, 0, self.engage)

    def send_detections(self):
        dets = self.detections()
        if not dets and self.mode not in (1, 4):
            return
        u16 = lambda v: int(min(max(v, 0.0), 1.0) * 65535)
        pad = lambda values, fill=0: list(values) + [fill] * (20 - len(values))
        target_index = 255
        for i, det in enumerate(dets):
            if det[0] == self.target_id:
                target_index = i
        self.frame_id = (self.frame_id + 1) & 0xFFFF
        self.mav.ecm_object_detections_send(
            int(time.time() * 1e6), self.frame_id, len(dets), target_index,
            pad([d[1] for d in dets]), pad([d[2] for d in dets]), pad([d[0] for d in dets], 65535),
            pad([u16(d[3]) for d in dets]), pad([u16(d[4]) for d in dets]),
            pad([u16(d[5]) for d in dets]), pad([u16(d[6]) for d in dets]))

    # ---- incoming ----------------------------------------------------------
    def handle_command(self, msg):
        m = self.m
        result = m.MAV_RESULT_ACCEPTED
        if msg.command == m.MAV_CMD_USER_1:
            mode = int(round(msg.param1))
            if mode in MODE_NAMES:
                print(f"  <- USER_1 set mode {mode} ({MODE_NAMES[mode]})")
                if mode != self.mode:
                    self.target_id, self.engage, self.visual_box = -1, 0, None
                self.mode = mode
            else:
                print(f"  <- USER_1 set mode {mode}: no such mode, DENIED")
                result = m.MAV_RESULT_DENIED
        elif msg.command == m.MAV_CMD_USER_2:
            self.target_id = int(round(msg.param1))
            print(f"  <- USER_2 set target {self.target_id}" + (" (cleared)" if self.target_id < 0 else ""))
            if self.target_id < 0:
                self.target_id, self.engage = -1, 0
        elif msg.command == m.MAV_CMD_USER_3:
            engage = int(round(msg.param1))
            if engage not in ENGAGE_NAMES or (engage != 0 and self.target_id < 0):
                print(f"  <- USER_3 set engage {engage}: no target locked, DENIED")
                result = m.MAV_RESULT_DENIED
            else:
                print(f"  <- USER_3 set engage {engage} ({ENGAGE_NAMES[engage]})")
                self.engage = engage
        elif msg.command == m.MAV_CMD_CAMERA_TRACK_RECTANGLE:
            box = (msg.param1, msg.param2, msg.param3, msg.param4)
            if self.mode != 4:
                print("  <- CAMERA_TRACK_RECTANGLE outside visual tracking mode, DENIED")
                result = m.MAV_RESULT_DENIED
            else:
                print("  <- CAMERA_TRACK_RECTANGLE top-left (%.3f, %.3f) bottom-right (%.3f, %.3f)" % box)
                self.visual_box = box
                self.target_id = VISUAL_TRACK_ID
        else:
            return
        self.mav.command_ack_send(msg.command, result, 0, 0, msg.get_srcSystem(), msg.get_srcComponent())
        self.send_status()      # "immediately when mode, target or engage changes"

    def run(self):
        m = self.m
        next_heartbeat = next_status = next_detections = 0.0
        while True:
            now = time.time()
            if now >= next_heartbeat:
                self.mav.heartbeat_send(m.MAV_TYPE_ONBOARD_CONTROLLER, m.MAV_AUTOPILOT_INVALID, 0, 0, m.MAV_STATE_ACTIVE)
                next_heartbeat = now + 1.0
            if now >= next_status:
                self.send_status()
                next_status = now + 0.1
            if now >= next_detections:
                self.send_detections()
                next_detections = now + 1.0 / 15

            while True:
                msg = self.link.recv_msg()
                if msg is None:
                    break
                if msg.get_type() == "COMMAND_LONG" and msg.target_system in (0, self.mav.srcSystem) \
                        and msg.target_component in (0, self.mav.srcComponent):
                    self.handle_command(msg)
            time.sleep(0.01)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--gcs", default="127.0.0.1:14550", help="where XionGCS listens (default %(default)s)")
    parser.add_argument("--sysid", type=int, default=1, help="our system id (default %(default)s, same as the vehicle)")
    parser.add_argument("--compid", type=int, default=191, help="our component id (default %(default)s, onboard computer)")
    args = parser.parse_args()

    print("Generating the xion dialect ...")
    module = load_dialect()

    from pymavlink import mavutil
    link = mavutil.mavlink_connection("udpout:" + args.gcs, source_system=args.sysid, source_component=args.compid)
    # mavutil built its own parser for the stock dialect: swap in ours
    link.mav = module.MAVLink(link, srcSystem=args.sysid, srcComponent=args.compid)
    link.mav.robust_parsing = True

    print(f"Fake ECM (system {args.sysid}, component {args.compid}) -> {args.gcs}. Ctrl+C to stop.")
    try:
        FakeEcm(module, link, link.mav).run()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
