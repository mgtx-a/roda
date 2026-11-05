"""Edit the supplied recording into a captioned guide and a small offline Roda clip.

Usage: python tools/make_tutorial.py recording.mp4 --ffmpeg path/to/ffmpeg.exe
Requires Pillow and FFmpeg on the editing machine only; neither is added to Roda.
The original recording is read-only. Outputs go into out/tutorial and res/tutorial.rdv.
"""
import argparse
import io
import json
import math
import struct
import subprocess
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'out/tutorial'
FPS = 12
SIZE = (1280, 720)
PACK_SIZE = (960, 540)
BG, PANEL, INK, DIM, ACCENT = '#17221f', '#22312b', '#f4f8f5', '#b9cfc3', '#79d5ad'
FONT_DIR = Path('C:/Windows/Fonts')
STEPS = [
    # duration, source start/end, title, explanatory lines, short chapter label
    (5, 5.1, 5.7, 'Click and hold', ['Hold the left mouse button', 'on your PDF file.'], 'Hold'),
    (3, 5.7, 7.3, 'Move a little', ['Drag the file a short distance.', 'Keep the mouse button held.'], 'Move'),
    (4, 7.3, 8.4, 'Press Space', ['The wheel opens beside', 'your pointer. Keep holding.'], 'Space'),
    (4, 14.1, 15.5, 'Go to Convert', ['Press Space again to switch', 'from Tools to Convert.'], 'Convert'),
    (5, 16.3, 19.8, 'Release on DOCX', ['Move onto DOCX, then let go', 'of the mouse button.'], 'Release'),
    (5, 24.4, 27.0, 'Your file is ready', ['The new Word file is saved.', 'Your original PDF is kept.'], 'Done'),
]


def font(size, bold=False):
    return ImageFont.truetype(str(FONT_DIR / ('segoeuib.ttf' if bold else 'segoeui.ttf')), size)


FONTS = {n: font(n) for n in (18, 20, 22, 24, 28, 34)}
BOLD = {n: font(n, True) for n in (18, 20, 24, 28, 34, 38, 56)}


def mouse(draw, x, y, held):
    draw.rounded_rectangle((x, y, x + 76, y + 112), radius=35, fill=PANEL, outline=DIM, width=3)
    if held:
        draw.rounded_rectangle((x + 5, y + 5, x + 37, y + 49), radius=14, fill=ACCENT)
    draw.line((x + 38, y + 3, x + 38, y + 51), fill=DIM, width=2)
    draw.line((x + 4, y + 53, x + 72, y + 53), fill=DIM, width=2)
    draw.rounded_rectangle((x + 32, y + 19, x + 44, y + 38), radius=5, fill=INK)


def arrow(draw, start, end, color=ACCENT):
    draw.line((*start, *end), fill=color, width=4)
    a = math.atan2(end[1] - start[1], end[0] - start[0])
    points = [end] + [(end[0] - 14 * math.cos(a + d), end[1] - 14 * math.sin(a + d)) for d in (-.5, .5)]
    draw.polygon(points, fill=color)


def point(x, y):
    return 32 + (x - 540) * 1.25, 94 + (y - 25) * 1.25


def focus(draw, xy, t, radius=32):
    # A slow, restrained ring is easier to follow than a flashing cursor.
    x, y = xy
    r = radius + 3 * math.sin(t * math.pi)
    draw.ellipse((x - r, y - r, x + r, y + r), outline=ACCENT, width=4)


def frame(scene, step, elapsed, global_time):
    im = Image.new('RGB', SIZE, BG)
    draw = ImageDraw.Draw(im)
    draw.text((32, 28), 'RODA', fill=ACCENT, font=BOLD[24])
    draw.text((120, 31), 'QUICK GUIDE', fill=DIM, font=FONTS[20])
    draw.rounded_rectangle((1050, 24, 1248, 64), radius=20, fill=PANEL)
    draw.text((1076, 30), 'PDF  →  Word', fill=INK, font=BOLD[20])
    im.paste(scene, (32, 94))
    draw.rounded_rectangle((32, 94, 832, 644), radius=10, outline='#42564b', width=2)
    draw.text((874, 105), f'0{step + 1} / 06', fill=ACCENT, font=BOLD[28])
    draw.text((874, 166), STEPS[step][3], fill=INK, font=BOLD[34])
    for i, line in enumerate(STEPS[step][4]):
        draw.text((874, 229 + i * 32), line, fill=DIM, font=FONTS[22])
    if step < 5:
        held = step != 4 or elapsed < 3.2
        mouse(draw, 876, 344, held)
        draw.text((974, 375), 'Keep holding' if held else 'Release', fill=INK, font=BOLD[22] if 22 in BOLD else BOLD[24])
        if step in (2, 3):
            draw.rounded_rectangle((876, 488, 1224, 554), radius=12, fill=ACCENT)
            draw.text((986, 500), 'Space', fill=BG, font=BOLD[28])
            draw.text((876, 574), 'Press once' if step == 2 else 'Press once more', fill=DIM, font=FONTS[20])
        elif step == 4:
            draw.rounded_rectangle((876, 495, 1065, 554), radius=10, fill=PANEL)
            draw.text((899, 507), 'DOCX = Word', fill=ACCENT, font=BOLD[20])
    else:
        draw.ellipse((880, 354, 948, 422), fill=ACCENT)
        draw.line((898, 388, 910, 399, 932, 376), fill=BG, width=6)
        draw.text((970, 366), 'Conversion complete', fill=INK, font=BOLD[20])
        draw.text((876, 495), 'Same steps for other files:', fill=DIM, font=FONTS[20])
        draw.text((876, 532), 'Hold → Move → Space', fill=INK, font=BOLD[20])
        draw.text((876, 566), 'Choose → Release', fill=INK, font=BOLD[20])
    if step == 0:
        focus(draw, point(790, 250), elapsed, 37)
    elif step == 1:
        arrow(draw, point(850, 201), point(805, 237))
    elif step == 2 and elapsed < 1.3:
        focus(draw, point(790, 250), elapsed, 40)
    elif step == 3:
        x, y = point(684, 72)
        draw.rounded_rectangle((x - 7, y - 7, x + 90, y + 41), radius=17, outline=ACCENT, width=4)
    elif step == 4 and elapsed < 3.5:
        focus(draw, point(897, 252), elapsed, 43)
    elif step == 5:
        x, y = point(866, 250)
        draw.rounded_rectangle((x - 39, y - 29, x + 41, y + 47), radius=12, outline=ACCENT, width=3)
        draw.text((x + 73, y - 8), 'New Word file', fill=INK, font=BOLD[20])
        arrow(draw, (x + 63, y + 13), (x + 45, y + 13))
        px, py = point(790, 250)
        draw.text((px - 53, py + 55), 'Original kept', fill=DIM, font=FONTS[18])
    for i, chapter in enumerate(STEPS):
        x = 32 + i * 205
        draw.rounded_rectangle((x, 675, x + 185, 679), radius=2, fill=ACCENT if i <= step else '#3b4e44')
        draw.text((x, 688), f'{i + 1}  {chapter[5]}', fill=INK if i == step else DIM, font=FONTS[18])
    return im


def read_exact(pipe, size):
    chunks = bytearray()
    while len(chunks) < size:
        block = pipe.read(size - len(chunks))
        if not block:
            break
        chunks.extend(block)
    return bytes(chunks)


def scenes(ffmpeg, source, begin, end):
    cmd = [ffmpeg, '-hide_banner', '-loglevel', 'error', '-ss', str(begin), '-i', str(source), '-t', str(end - begin), '-an',
           '-vf', f'crop=640:440:540:25,scale=800:550:flags=lanczos,fps={FPS}', '-pix_fmt', 'rgb24', '-f', 'rawvideo', 'pipe:1']
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE)
    result = []
    while data := read_exact(p.stdout, 800 * 550 * 3):
        if len(data) != 800 * 550 * 3:
            raise RuntimeError('Truncated decoded frame')
        result.append(Image.frombytes('RGB', (800, 550), data))
    if p.wait() or not result:
        raise RuntimeError('Could not decode source recording')
    return result


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('source', type=Path)
    ap.add_argument('--ffmpeg', required=True)
    args = ap.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    output = OUT / 'Roda-quick-guide.mp4'
    if args.source.resolve() == output.resolve():
        raise ValueError('Choose the original recording as input; the edited output is a separate file.')
    frames_count = sum(s[0] for s in STEPS) * FPS
    cmd = [args.ffmpeg, '-hide_banner', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '1280x720',
           '-r', str(FPS), '-i', 'pipe:0', '-an', '-c:v', 'libx264', '-preset', 'medium', '-crf', '19', '-pix_fmt', 'yuv420p',
           '-movflags', '+faststart', '-y', str(output)]
    enc = subprocess.Popen(cmd, stdin=subprocess.PIPE)
    pack = bytearray(b'RDCLIP1\0' + struct.pack('<4I', *PACK_SIZE, FPS, frames_count))
    prev = None
    index = 0
    poster_frames = []
    manifest = []
    for step, (duration, begin, end, title, _, _) in enumerate(STEPS):
        source_frames = scenes(args.ffmpeg, args.source, begin, end)
        manifest.append({'title': title, 'start': index / FPS, 'duration': duration, 'source': [begin, end]})
        for f in range(duration * FPS):
            # Hold the important last frame so viewers have time to read each instruction.
            scene = source_frames[min(f, len(source_frames) - 1)]
            image = frame(scene, step, f / FPS, index / FPS)
            enc.stdin.write(image.tobytes())
            small = image.resize(PACK_SIZE, Image.Resampling.LANCZOS)
            # Quantise almost-invisible capture noise before delta compression.
            small = small.point(lambda n: n & 0xFC)
            box = (0, 0, *PACK_SIZE) if f == 0 else ImageChops.difference(prev, small).getbbox()
            if box:
                delta = small.crop(box)
                buf = io.BytesIO()
                delta.save(buf, 'WEBP', lossless=f == 0, quality=88, method=6)
                data = buf.getvalue()
                pack.extend(struct.pack('<5I', box[0], box[1], box[2] - box[0], box[3] - box[1], len(data)))
                pack.extend(data)
            else:
                pack.extend(struct.pack('<5I', 0, 0, 0, 0, 0))
            prev = small
            if f == int(duration * FPS / 2):
                image.save(OUT / f'step-{step + 1}.png')
                poster_frames.append(image.resize((640, 360), Image.Resampling.LANCZOS))
            index += 1
        print(f'{step + 1}/6 {title}', flush=True)
    enc.stdin.close()
    if enc.wait():
        raise RuntimeError('Video encoding failed')
    (ROOT / 'res/tutorial.rdv').write_bytes(pack)
    sheet = Image.new('RGB', (1280, 1080), BG)
    for i, im in enumerate(poster_frames):
        sheet.paste(im, ((i % 2) * 640, (i // 2) * 360))
    sheet.save(OUT / 'edited-storyboard.jpg', quality=94)
    (OUT / 'edit.json').write_text(json.dumps({'fps': FPS, 'seconds': frames_count / FPS, 'chapters': manifest}, indent=2), encoding='utf-8')
    print(f'Video: {output.stat().st_size:,} bytes. Embedded clip: {len(pack):,} bytes.')


if __name__ == '__main__':
    main()
