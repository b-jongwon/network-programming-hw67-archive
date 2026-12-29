"""Compile the restored mux pair in a temporary directory and validate on loopback."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import socket
import subprocess
import tempfile
import time
import re

def verify(build, size):
    payload = bytes(65 + i % 26 for i in range(size))
    (build / "rfc1180.txt").write_bytes(payload)
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        port = str(probe.getsockname()[1])
    jobs = []
    def launch(*args):
        proc = subprocess.Popen(args, cwd=build, stdin=subprocess.PIPE,
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        jobs.append(proc)
        return proc
    with ThreadPoolExecutor(max_workers=4) as pool:
        try:
            server = launch("./mux_server", port)
            status = pool.submit(server.communicate, timeout=95)
            time.sleep(.25)
            clients = []
            for role in (2, 2, 1):
                c = launch("./mux_client", "127.0.0.1", port)
                clients.append(pool.submit(c.communicate, f"{role}\n".encode(), timeout=90))
                time.sleep(.15)
            log, err = status.result()
            assert not err and log.count(b"Forward  client") == 2*((size+1023)//1024)
            for i, job in enumerate(clients):
                out, errors = job.result()
                assert not errors and jobs[i+1].returncode == 0
                if i < 2:
                    start = re.search(rb"^Socket fd: (\d+) max_fd: \d+\n",out,re.M)
                    assert start
                    assert out[start.end():] == payload + b"[Rx] TERMINATE\nSocket close: " + start[1] + b"\n"
            assert server.returncode == 0
            print(size, "bytes: both receivers matched")
        finally:
            for proc in jobs:
                if proc.poll() is None:
                    proc.kill()
                proc.wait()

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as folder:
        target = Path(folder)
        for role in ("server", "client"):
            base = "mux_" + role
            src = (Path(__file__).parent / "mux" / (base + ".c")).read_text(encoding="utf8")
            src = src.replace("htonl(INADDR_ANY)", "htonl(INADDR_LOOPBACK)")
            subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror","-x","c","-","-o",str(target/base)],input=src.encode(),check=True)
        for size in (0,2048,63924):
            verify(target,size)
