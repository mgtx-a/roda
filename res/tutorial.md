# Recorded quick guide

`tutorial.rdv` is an annotated, cropped edit of the project owner's screen recording, supplied on
5 November 2026. It shows one PDF-to-DOCX conversion. The desktop edges, unrelated windows,
idle time, and separate merge example are omitted. The guide is silent and uses visible captions.

The 26-second recording is bundled in the executable. It plays without FFmpeg, Media Foundation,
a browser, or a media-player installation, including in Lite. Existing libwebp decodes its frames.
The guide does not record the desktop, read user documents, or initiate real conversion jobs.

To rebuild the edit from the original recording (not included in this repository):

```
python tools/make_tutorial.py "path/to/original.mp4" --ffmpeg "path/to/ffmpeg.exe"
```

The editing machine needs Pillow, Segoe UI, and FFmpeg with H.264 encoding. This creates the MP4
preview and storyboard in `out/tutorial/` and updates `res/tutorial.rdv`. Editing tools are not shipped.

The little-endian clip format starts with `RDCLIP1\0`, then four 32-bit integers: canvas width,
height, frames per second, and frame count. Each frame has five 32-bit integers (x, y, width,
height, payload size), then a WebP rectangle replacing that part of the opaque canvas. An all-zero
record holds the preceding frame. Each chapter starts with a complete frame so seeking can restart
there. The player validates bounds and decoded dimensions before writing pixels.

Run `tests/tutorial_clip_test.cpp` against the existing libwebp objects to validate indexing and
all native frame decodes. `python tests/check_tutorial.py` additionally checks seeking against
linear playback and writes a frame from the embedded version for visual review.
