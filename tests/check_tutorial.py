"""Decode every embedded video frame and check seeking against linear playback."""
import io
import struct
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1]
data = (root / 'res/tutorial.rdv').read_bytes()
assert data[:8] == b'RDCLIP1\0'
w, h, fps, count = struct.unpack_from('<4I', data, 8)
assert (w, h, fps, count) == (960, 540, 12, 312)
at, frames = 24, []
for _ in range(count):
    x, y, fw, fh, size = struct.unpack_from('<5I', data, at)
    at += 20
    patch = Image.open(io.BytesIO(data[at:at + size])).convert('RGB') if size else None
    if patch:
        assert patch.size == (fw, fh) and x + fw <= w and y + fh <= h
    frames.append((x, y, fw, fh, patch))
    at += size
assert at == len(data)
canvas = Image.new('RGB', (w, h))
checks = {0, 59, 60, 95, 96, 143, 144, 191, 192, 251, 252, 311}
expected = {}
for i, (x, y, fw, fh, patch) in enumerate(frames):
    if patch:
        canvas.paste(patch, (x, y))
    if i in checks:
        expected[i] = canvas.tobytes()
for target in sorted(checks):
    key = target
    while frames[key][:4] != (0, 0, w, h):
        key -= 1
    canvas = Image.new('RGB', (w, h))
    for x, y, _, _, patch in frames[key:target + 1]:
        if patch:
            canvas.paste(patch, (x, y))
    assert canvas.tobytes() == expected[target]
# Review the actual embedded version, not just the MP4 export.
out = root / 'out/tutorial'
out.mkdir(parents=True, exist_ok=True)
canvas.save(out / 'embedded-last-frame.png')
print(f'All {count} frames decode; {len(checks)} seeks match linear playback. {len(data):,} bytes.')
