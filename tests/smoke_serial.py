#!/usr/bin/env python3
"""Launch the GUI offscreen against a pseudo-terminal fake controller."""

import os
import pty
import select
import shutil
import subprocess
import sys
import tempfile
import time


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    executable = sys.argv[1] if len(sys.argv) > 1 else os.path.join(root, "build", "LEDControl")
    if not os.path.isfile(executable):
        print("executable not found:", executable, file=sys.stderr)
        return 2

    master, slave = pty.openpty()
    port_name = os.ttyname(slave)
    screenshot = tempfile.NamedTemporaryFile(suffix=".png", delete=False)
    screenshot.close()
    config_dir = tempfile.mkdtemp(prefix="ledcontrol-config-")

    environment = os.environ.copy()
    environment["QT_QPA_PLATFORM"] = "offscreen"
    environment["XDG_CONFIG_HOME"] = config_dir
    process = subprocess.Popen(
        [executable, "--port", port_name, "--screenshot", screenshot.name],
        cwd=root,
        env=environment,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )

    pending = b""
    frames = []
    deadline = time.monotonic() + 5.0
    try:
        while process.poll() is None and time.monotonic() < deadline:
            ready, _, _ = select.select([master], [], [], 0.05)
            if not ready:
                continue
            try:
                chunk = os.read(master, 256)
            except OSError:
                continue
            if not chunk:
                continue
            pending += chunk
            while len(pending) >= 8:
                frame, pending = pending[:8], pending[8:]
                frames.append(frame)
                if len(frame) == 8 and frame[0:1] == b"$" and frame[1:2] == b"4":
                    reply = b"$000AB00"
                else:
                    reply = b"$"
                os.write(master, reply)
    finally:
        if process.poll() is None:
            process.kill()
        stdout, stderr = process.communicate(timeout=2)
        os.close(master)
        os.close(slave)
        shutil.rmtree(config_dir, ignore_errors=True)

    if process.returncode != 0:
        print(stdout.decode(errors="replace"))
        print(stderr.decode(errors="replace"), file=sys.stderr)
        print("GUI exited with", process.returncode, file=sys.stderr)
        return 1
    if not os.path.getsize(screenshot.name):
        print("screenshot was not written", file=sys.stderr)
        return 1

    opcodes = [frame[1:2].decode(errors="replace") for frame in frames]
    if len(frames) < 4 or any(frame[0:1] != b"$" for frame in frames):
        print("unexpected frames:", frames, file=sys.stderr)
        return 1
    if opcodes[:4] != ["4", "4", "4", "4"]:
        print("expected handshake plus CH2-CH4 reads, got:", frames, file=sys.stderr)
        return 1

    print("smoke test passed: %d frames, port %s" % (len(frames), port_name))
    os.unlink(screenshot.name)
    return 0


if __name__ == "__main__":
    sys.exit(main())
