"""Run the API suite on a disposable database, never on a user's running server."""
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time
from urllib.request import urlopen

with tempfile.TemporaryDirectory() as work:
    Path(work, 'data').mkdir()
    with socket.socket() as sock:
        sock.bind(('127.0.0.1', 8080))
    server = subprocess.Popen([str(Path(sys.argv[1]).resolve())], cwd=work)
    try:
        for _ in range(100):
            if server.poll() is not None:
                raise RuntimeError(f'REST server stopped: {server.returncode:#x}')
            try:
                with urlopen('http://127.0.0.1:8080/health', timeout=1) as res:
                    if res.status == 200:
                        break
            except OSError:
                time.sleep(0.1)
        else:
            raise RuntimeError('REST server did not respond')
        subprocess.run([sys.executable, str(Path(__file__).with_name('cac.py'))],
                       check=True, timeout=60)
    finally:
        server.terminate()
        server.wait(timeout=5)
