"""Run from image12-practice with both course inputs present."""
from pathlib import Path
import subprocess
import tempfile

import numpy as np
from PIL import Image


def verify(folder, size):
    base = Path(folder)
    with Image.open(base / "test.tif") as image:
        assert image.size == size and image.tag_v2[258] == (16,)
        values = np.asarray(image).reshape(-1)
    raw = np.fromfile(base / "test.dat", dtype=np.uint8)
    assert raw.size * 8 == values.size * 12
    # Independent reference: read the bit stream MSB first, in 12-bit groups.
    weights = 2 ** np.arange(11, -1, -1, dtype=np.uint16)
    for offset in range(0, values.size, 100000):
        chunk = values[offset:offset + 100000]
        start = offset * 3 // 2
        bits = np.unpackbits(raw[start:start + chunk.size * 3 // 2])
        np.testing.assert_array_equal(bits.reshape(-1, 12) @ weights, chunk)
    print(folder, values.size, "pixels verified, range", values.min(), values.max())


verify("practice6", (3072, 10000))
verify("practice7", (1000, 1000))
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    xml = root / "order.xml"
    xml.write_bytes(Path("practice6/order.xml").read_bytes())
    tif = root / "test.tif"
    dat = root / "test.dat"
    for pixels, expected in [([0, 4095, 0xABC, 0xDEF], 0), ([4096, 1], 1), ([1], 1)]:
        Image.fromarray(np.array([pixels], dtype=np.uint16)).save(tif)
        assert subprocess.run(["bin/Practice6.exe", xml]).returncode == expected
        assert dat.read_bytes() == bytes.fromhex("00 0f ff ab cd ef")
    xml.write_bytes(Path("practice7/order.xml").read_bytes())
    before = tif.read_bytes()
    assert subprocess.run(["bin/Practice7.exe", xml]).returncode == 1
    assert tif.read_bytes() == before
    xml.write_text("<root/>")
    assert subprocess.run(["bin/Practice7.exe", xml]).returncode == 1
print("All checks passed.")
