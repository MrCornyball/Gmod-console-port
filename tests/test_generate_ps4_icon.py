#!/usr/bin/env python3
import pathlib
import struct
import subprocess
import tempfile

root = pathlib.Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as temp:
    output = pathlib.Path(temp) / "icon.png"
    subprocess.run(["python3", str(root / "scripts/generate-ps4-icon.py"), str(output)], check=True)
    data = output.read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    width, height, depth, color = struct.unpack(">IIBB", data[16:26])
    assert (width, height, depth, color) == (512, 512, 8, 2)
    assert b"tRNS" not in data
print("PS4 icon generator tests passed.")
