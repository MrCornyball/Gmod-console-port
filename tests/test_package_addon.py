#!/usr/bin/env python3
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile
import struct

ROOT = Path(__file__).resolve().parents[1]
PACKER = ROOT / "tools" / "package-addon.py"

def main():
    with tempfile.TemporaryDirectory() as tmp:
        base = Path(tmp)
        content = base / "content"
        (content / "lua" / "autorun").mkdir(parents=True)
        payload = b'print("hello")\n'
        (content / "lua" / "autorun" / "init.lua").write_bytes(payload)
        output = base / "sample.sbox"
        subprocess.run([
            sys.executable, str(PACKER), "--id", "local.sample",
            "--name", "Sample Addon", "--author", "Tester",
            "--version", "1.0.0", "--api-version", "1",
            "--input-dir", str(content), "--output", str(output)
        ], check=True, capture_output=True, text=True)
        data = output.read_bytes()
        assert data[:8] == b"SBOXADD1"
        manifest_size = struct.unpack_from("<I", data, 8)[0]
        manifest = data[12:12 + manifest_size].decode()
        assert "id=local.sample\n" in manifest
        assert "name=Sample Addon\n" in manifest
        assert "file=lua/autorun/init.lua|" + hashlib.sha256(payload).hexdigest() + "|" + str(len(payload)) in manifest
        offset = 12 + manifest_size
        count = struct.unpack_from("<I", data, offset)[0]
        assert count == 1

        bad = subprocess.run([
            sys.executable, str(PACKER), "--id", "../escape",
            "--name", "Bad", "--author", "Tester", "--version", "1.0.0",
            "--input-dir", str(content), "--output", str(base / "bad.sbox")
        ], capture_output=True, text=True)
        assert bad.returncode == 2
        assert not (base / "bad.sbox").exists()
    print("Addon package builder tests passed.")

if __name__ == "__main__":
    main()
