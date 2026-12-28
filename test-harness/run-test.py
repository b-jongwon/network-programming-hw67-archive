import concurrent.futures
import re
import socket
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent
ALL = (ROOT / "rfc1180.txt").read_bytes()
SEND_LOG = re.compile(rb"\[Tx\] File read len: (\d+)")
SRV_LOG = re.compile(rb"Forward  client \[6\] ---> client \[(\d)\] \(1032 Bytes\)")

def wait_line(path, needle, process, timeout=10):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if needle in path.read_bytes():
            return
        if process.poll() is not None:
            raise AssertionError((path, process.returncode, path.read_bytes()))
        time.sleep(.02)
    raise AssertionError((path, needle))

def run_case(name, content, wait_for_timeout=False):
    d = ROOT / name
    d.mkdir(exist_ok=True)
    (d / "rfc1180.txt").write_bytes(content)
    with socket.socket() as port_socket:
        port_socket.bind(("127.0.0.1", 0))
        port = str(port_socket.getsockname()[1])
    procs = {}

    def launch(label, exe, args, role=None):
        log = d / (label + ".log")
        err = d / (label + ".err")
        with log.open("wb") as out, err.open("wb") as stderr:
            p = subprocess.Popen([str(ROOT / exe), *args], cwd=d, stdout=out,
                                 stderr=stderr, stdin=subprocess.PIPE)
        procs[label] = (p, log, err)
        if role:
            if label == "sender":
                time.sleep(.10)
            p.stdin.write(role)
            p.stdin.close()
        return p

    try:
        launch("server", "mux_server.exe", [port])
        time.sleep(.5)
        for i in (4, 5):
            recv = launch(f"receiver{i}", "mux_client.exe", ["127.0.0.1", port], b"2\n")
            wait_line(procs[f"receiver{i}"][1], b"Socket fd: 3 max_fd: 3\n", recv)
        if wait_for_timeout:
            time.sleep(3.2)
        t = time.monotonic()
        launch("sender", "mux_client.exe", ["127.0.0.1", port], b"1\n")
        for label in ("sender", "receiver4", "receiver5", "server"):
            p, log, err = procs[label]
            assert p.wait(timeout=80) == 0, (label, log.read_bytes()[-500:], err.read_bytes())
            assert err.read_bytes() == b"", (label, err.read_bytes())
        elapsed = time.monotonic() - t
        received = [procs[f"receiver{i}"][1].read_bytes().split(
                    b"Socket fd: 3 max_fd: 3\n", 1)[1] for i in (4, 5)]
        assert received == [content, content], [len(item) for item in received]
        sizes = [len(content[i:i+1024]) for i in range(0, len(content), 1024)]
        sender_log = procs["sender"][1].read_bytes()
        assert list(map(int, SEND_LOG.findall(sender_log))) == sizes, sender_log[-500:]
        assert elapsed >= len(sizes) - 1, elapsed
        server_log = procs["server"][1].read_bytes()
        assert SRV_LOG.findall(server_log) == [b"4", b"5"] * len(sizes), server_log[-500:]
        assert server_log.splitlines()[:3] == [
            f"connected client: {i} (fd_max: {i})".encode() for i in (4, 5, 6)]
        assert len(re.findall(rb"^closed client: [456]$", server_log, re.M)) == 3
        print(f"PASS {name}: two identical copies, {len(content)} bytes, "
              f"{len(sizes)} packets, four clean exits, {elapsed:.2f}s", flush=True)
    finally:
        for p, _, _ in procs.values():
            if p.poll() is None:
                p.kill()
                p.wait()

with concurrent.futures.ThreadPoolExecutor() as pool:
    cases = [
        pool.submit(run_case, "rfc-full", ALL, True),
        pool.submit(run_case, "rfc-exact", ALL[:2048]),
        pool.submit(run_case, "rfc-empty", b""),
    ]
    for f in concurrent.futures.as_completed(cases):
        f.result()
