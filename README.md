# Roda

Roda (Malay for "wheel") changes files from one type to another on your Windows PC. Photo to PDF,
video to MP4, Word to PDF, and many more.

You drag a file, press a key, and a wheel of choices pops up under your mouse. Drop the file on a
choice and Roda does the rest. Everything happens on your own computer: nothing is uploaded.

Works on Windows 10 and 11. No installing, no admin rights, no account.

![The wheel for a photo: Tools on the left (Compress, Resize, Crop, Rotate...), Convert on the right (PNG, WebP, PDF, ZIP...)](docs/wheel.png)

*The wheel for a photo. Left: Tools. Right: Convert, one press of Tab away.*

## Get it
Download it from the [latest release](https://github.com/mgtx-a/roda/releases/latest).

### Which file do I download?

| | **Full** (recommended) | **Lite** |
|---|---|---|
| Most PCs (Intel / AMD) | **[Roda-x64-full.zip](https://github.com/mgtx-a/roda/releases/latest/download/Roda-x64-full.zip)** | **[Roda-x64.exe](https://github.com/mgtx-a/roda/releases/latest/download/Roda-x64.exe)** |
| Windows on ARM (Snapdragon) | **[Roda-arm64-full.zip](https://github.com/mgtx-a/roda/releases/latest/download/Roda-arm64-full.zip)** | **[Roda-arm64.exe](https://github.com/mgtx-a/roda/releases/latest/download/Roda-arm64.exe)** |
| How to start | Unzip it: you get one **Roda** folder. Open it and run **Roda.exe** (keep the folder together) | One file: just run it |
| Size | about 11 MB | about 3 MB |
| Photos, documents, spreadsheets, ZIP / TAR, subtitles | ✅ | ✅ |
| **PDFs** (to Word, sign, merge, remove pages…) | ✅ | ❌ |
| **Audio** (MP3, WAV, FLAC…) | ✅ | ❌ |
| **Video** (MP4, trim, GIF…) | ✅ | ❌ |

### x64 or ARM?
It depends on the chip inside your PC. **Almost all Windows PCs are x64**; pick ARM only if you're sure.

- **x64**: PCs with an **Intel** or **AMD** chip. Most desktops and laptops, for example any PC with an
  Intel Core i3 / i5 / i7, Core Ultra, Pentium or Celeron, or an AMD Ryzen or Athlon chip.
- **ARM**: newer thin laptops with a **Qualcomm Snapdragon** or **Microsoft SQ** chip, for example
  Copilot+ PCs with Snapdragon X Plus or X Elite, Surface Pro X, and Surface Pro 11 or Surface Laptop 7
  with Snapdragon.

**Check your own PC** (takes 10 seconds):
1. Press **Windows key + I** to open Settings.
2. Go to **System → About** (at the bottom of the list).
3. Under **Device specifications**, look at two lines:
   - **Processor**: *Intel* or *AMD* means x64. *Snapdragon* or *Microsoft SQ* means ARM.
   - **System type**: *x64-based processor* means x64. *ARM-based processor* means ARM.

Picked the wrong one? Nothing breaks. On an ARM PC the x64 version still runs (Windows translates it,
a little slower). On an x64 PC the ARM version just won't start: download the x64 one instead.

Put it anywhere you like, even a USB stick. To remove Roda, just delete it (or the folder). Windows
SmartScreen may warn that the app is unrecognised because it isn't signed: choose **More info → Run
anyway**.

## How to use it
1. Double-click `Roda.exe`. A small wheel icon appears near the clock.
2. Start dragging a file, as if you were moving it.
3. While still holding the mouse button, press **Space**. A wheel of tools opens: smaller, resized,
   cropped, rotated, pages removed... (Tools). Press **Space** or **Tab** again for the other wheel,
   **Convert**: the formats it can change into, and ZIP.

   However you open it, the wheel starts on Tools. A file without tools (a Word document, say) starts
   on Convert instead.

   The names of the two wheels sit above the wheel, so you can see which one is open. You can also
   drag onto a name to switch to that wheel.
4. Let go of the mouse on the choice you want. Some choices, like **Resize…**, **Crop** or **Trim**,
   then open a small panel to finish. It shows where the result will be saved.
   **Resize…** has the usual sizes (50%, 1920 px, 1080 px; 1080p, 720p, 480p for videos) as one click,
   or pick one with **Tab** or the arrows and press **Enter**.
5. A small card in the bottom-right corner shows the progress. When it's done, click **Open** or
   **Show in folder**. Missed it? Right-click the wheel icon near the clock and look in **Recent**: your
   last 10 results are there, with **Open**, **Show in folder**, and why something failed.

The new file is saved next to the original, with the same name: `photo.jpg` becomes `photo.png`.
**Your original file is never changed.**

To cancel: press **Esc**, or let go in the middle of the wheel. Let go anywhere else by mistake and
nothing happens to the file: the wheel stays open until you click a choice, its ✕ or its centre, or press Esc. Drop or drag new files and it takes those instead. To stop a job that's running, click the
**×** on its card.

The first time you start Roda, a **26-second video guide** shows a real PDF-to-Word conversion.
Mouse-button graphics, Space key cues and highlights explain each action: click and hold the file,
move it a little, press **Space**, switch to **Convert**, then release on **DOCX**. You only watch;
there is no practice task to finish and none of your files is opened or converted.

Use **Pause**, **Replay**, or click the progress bar to revisit a moment. Space pauses or plays the
guide, Left/Right skip three seconds, and Esc or **Done** closes it. It starts paused when Windows'
reduced-motion setting is on. Watch again from the tray menu's **Take the tour**.
The guide is bundled in the exe and plays offline in both editions without a video player or media
engine. Its PDF example uses Full; Lite follows the same gestures for its supported file types.

Space is safe: if the wheel doesn't open, the file just drops back where it was. (Shift and Ctrl
still open the Convert and Tools wheels too, but Windows also uses them while you drag: a drop with
Ctrl held makes a copy, with Shift a move.)

### The floating button
A small round Roda button floats at the side of the screen, half see-through until the pointer comes.
- **Drop files on it:** the wheel opens there with their choices. Click one.
- **Click it:** the wheel opens empty and waits for files to be dragged onto it.
- **Drag it** anywhere: let go and it settles against the nearer side. It stays where you leave it.
- **Right-click it** for Roda's menu. **Floating button** there switches it off (and on again from the
  wheel icon near the clock).

It steps aside while a game or a full-screen video is in front.

### Other ways to open the wheel
- **Right-click:** select files and right-click them, then choose **Roda…**. On Windows 11, hold
  **Shift** while you right-click (or choose *Show more options*). You can turn it off in Settings.
- **Keyboard:** select files in File Explorer and press **Ctrl+Alt+R**. Use the arrow keys to choose,
  **Tab** for the next wheel, **Enter** to go, **Esc** to cancel. You can also click the wheel's names.
- **Wheel first, files after:** press **Ctrl+Alt+R** (or **Ctrl+Alt+M**) with nothing selected. An empty
  wheel waits at the pointer: drag files onto it and it fills with their choices. Drop on one, or drop
  anywhere on the wheel and click a choice after. No files to drag? Click **Choose files…** under it
  (or press **Enter**). Click its centre or press **Esc** to close it.

  A wheel that already holds files takes other files dropped on it: their own choices replace the old
  ones, and nothing runs until you click one.
- **Without dragging at all:** right-click the wheel icon near the clock and choose **Choose files…**.
  Pick your files, and the wheel opens for them. Click a choice, or a wheel's name to switch.
- **From a ZIP or an Outlook email:** drag a file straight out of an open ZIP folder or an email.
  The result is saved in your **Downloads** folder.

### Merge files into one PDF
Dragging one PDF? Drop it on **Merge with…** (Tools), then pick the files to add to it.

Select two or more PDFs or pictures, then either press **Ctrl+Alt+M**, or right-click them and choose
**Merge into one PDF** (on Windows 11, Shift + right-click). A list of the files opens: drag them
into the order you want (or pick one and press **Alt+↑/↓**), then click **Merge**. The new PDF is saved
next to the first file.

Nothing selected? Press **Ctrl+Alt+M** anyway: the wheel waits for you to drag the PDFs onto it, then
offers **Merge PDF** (see above). In the list, drag more files in or click **Add files…**; the **✕**
on a row takes that file out again. A long list scrolls (mouse wheel or arrows). The list stays open
while you look in Explorer.

**Remove pages** works on one PDF at a time: it shows that PDF's pages, so the ones you click away are
only ever removed from it.

### Tips
- Press **Space** **after** you start dragging, not before.
- The wheel only shows choices that work for the files you're dragging.
- A wheel has at most 8 choices. When there are more, the last one is **More…**: drop on it for a list
  of the rest.
- The wheel won't pop up while a game or full-screen video is in front.

## What it can do

| Files | Change into | Tools |
|---|---|---|
| **Photos** (JPG, PNG, WebP, GIF, BMP, TIFF, ICO, SVG, HEIC, AVIF) | JPG, PNG, WebP, PDF, TIFF, BMP, ICO | Make smaller, resize, crop, rotate, flip, remove photo info, join into one PDF |
| **PDFs** \* | Pictures (PNG, JPG), text, Word (DOCX), Excel (XLSX), ebook (EPUB), PowerPoint (PPTX), MP3 (read aloud) | Fill in forms, type text, sign (draw with the mouse), add a picture, remove pages, split into pages, take out the pictures, rotate, join PDFs |
| **Documents** (Word DOCX, Markdown, HTML, RTF, TXT) | Each other, and ebook (EPUB) | |
| **Word, Excel, PowerPoint** | PDF (only if Microsoft Office is on your PC) | |
| **Spreadsheets** (Excel XLSX and XLS, ODS, CSV, TSV) | XLSX, ODS, CSV, TSV | |
| **Subtitles** (SRT, VTT) | Each other, or plain text | |
| **Audio** \* (MP3, M4A, WAV, FLAC, OGG, Opus, AIFF, WMA) | Each other | Cut a part, make smaller, join several |
| **Video** \* (MP4, MOV, MKV, WebM, AVI, WMV, GIF) | Each other, or GIF, or just the sound | Cut a part, make smaller, mute, 1080p / 720p / 480p, crop |
| **ZIP and TAR files** | | Unpack into a folder |
| **Anything, folders too** | ZIP, TAR.GZ, TAR | |

Pictures, PDFs and videos also have **Float** (Tools): a small window that stays on top of your screen.

\* Full version only.

### Sign, fill in or add to a PDF
Drag a PDF, press **Ctrl**, and drop on **Fill form**, **Sign** or **Add picture**. A window shows the
PDF, and the same tools are in all three:

- **Form boxes** (in PDFs that have real form fields) are tinted blue. Click one to type, tick it or
  choose from its list. **Tab** goes to the next box.
- **Add text** puts a text box on the page: type, then drag it where you want. Drag its corner dot to
  make the letters bigger or smaller. Works on any PDF, even one without form boxes.
- **Sign** opens a white pad: sign with your mouse (or pen), click **Use**, then drag the signature
  into place and resize it with its corner dot.
- **Picture…** places a PNG or JPG (a stamp, a logo, a scanned signature) the same way.
- Use **‹ ›** to move between pages. The **×** on something removes it.
- Click **Save**. You get `report filled.pdf` (or `signed`, `edited`); the original stays as it was.

The signature is a picture on the page, not a certificate-based digital signature. Typed text uses a
standard font that has Western European letters only.

### Settings
Right-click the wheel icon near the clock and choose **Settings**. There you can change:
- the keys that open the wheel, and the Ctrl+Alt+R shortcut
- where new files are saved (next to the original, or always in one folder)
- picture quality
- light or dark look
- start Roda with Windows
- the right-click items in File Explorer (on unless you turn them off)

Changes work straight away.

### Things it can't do (yet)
- Read text from scanned PDFs, or open password-protected PDFs.
- Turn every PDF table into a perfect spreadsheet: PDF to Excel works well for neat tables, less well
  for tables with merged cells or text that wraps inside a cell.
- Turn Word files into PDF without Microsoft Office.
- Open RAR files.
- Read aloud in Malay: MP3 uses the voices Windows has, which are usually English only.
- Save pictures as AVIF or HEIC (it can open them, but not save them).
- Work with touch screens or pens.
- Other languages besides English.
- Take files dragged from a program that runs as administrator (Windows blocks this).

## Privacy
**Roda never connects to the internet.** It has no ads, no tracking and no update checks, and your
files never leave your computer.

What Roda does on your PC, in plain words:

- **Mouse and keys:** it notices when you start dragging a file, and only then checks for
  Space, Tab, Shift, Ctrl and Esc. The video guide accepts ordinary playback keys while its window
  has focus. It doesn't record your typing.
- **Your files:** it reads the files you drop on the wheel and saves the new file next to them (or in
  the folder you chose). Each job runs as its own small helper process, so one broken file can't crash
  Roda.
- **Read aloud (PDF to MP3)** uses the voice built into Windows. It works offline; nothing is sent
  anywhere.
- **Audio, video and PDFs** are handled by helper files in the `engines` folder (FFmpeg and PDFium).
  They run on your PC, can only read and write files, and contain no internet code.
- **Microsoft Office:** for Word/Excel/PowerPoint to PDF, Roda asks your own Office to do it, hidden in
  the background. It opens your file read-only.
- **Settings and log:** saved in a `data` folder next to `Roda.exe` (or in `%APPDATA%\Roda` if that
  folder can't be written to). The log is a small text file that says what Roda did. The video tour
  plays a bundled recording in memory; it does not record the screen, read your files, or create
  practice documents. The **Recent** list is kept in memory only, and is gone
  when Roda closes.
- **Temporary files:** previews, and files dragged out of ZIPs or emails, go in `%TEMP%\Roda` and are
  deleted when Roda closes.
- **Start with Windows:** if you turn it on, Roda puts a shortcut in your Startup folder. Turning it off
  removes the shortcut.
- **Registry:** the only thing Roda writes there is its right-click items (**Roda…** and **Merge into
  one PDF**), under `HKEY_CURRENT_USER\Software\Classes\*\shell\Roda`, `...\Directory\shell\Roda` and
  `...\SystemFileAssociations\<type>\shell\RodaMerge`. They're on from the first start; turning them off
  in Settings removes them. Roda only reads two things: your light/dark setting, and whether Office is installed.
- **Clipboard:** only read when you paste text into a PDF (Ctrl+V).

## For developers

### Command line
Roda can also convert from a script (use `start /wait` in cmd):

    Roda.exe --convert photo.png photo.webp
    Roda.exe --convert a.jpg b.png merged.pdf
    Roda.exe --convert photo.jpg small.jpg --op tool.compress --option q=60
    Roda.exe --convert photo.jpg out.jpg --op tool.resize --option w=800
    Roda.exe --convert folder notes.txt pack.zip
    Roda.exe --convert pack.zip outdir\
    Roda.exe --convert report.pdf report.docx
    Roda.exe --convert report.pdf outdir\ --op to.png --option dpi=150
    Roda.exe --convert report.pdf outdir\ --op pdf.split
    Roda.exe --convert report.pdf short.pdf --op pdf.remove --option "pages=2, 5-7"
    Roda.exe --convert form.pdf filled.pdf --op pdf.fill --option "set=name=Ahmad;agree=on;size=M"
    Roda.exe --convert book.xlsx book.csv
    Roda.exe --convert video.mkv video.mp4
    Roda.exe --convert video.mp4 clip.mp4 --op media.trim --option start=12 --option end=45
    Roda.exe --info photo.webp

It exits with 0 when it worked, 1 when the file couldn't be converted (with an `error:` line), and 2 for
wrong arguments.

### Build
Needs Zig 0.17. Set `ZIG=zig` to use the one on your `PATH`.

    ./build.sh [outdir] [x64|arm64|all]    # -> out/x64/Roda.exe, out/arm64/Roda.exe
    bash tests/run_tests.sh out/x64/Roda.exe

The FFmpeg in `engines\ffmpeg` is built separately on Linux by `tools/ffmpeg/build.sh` (GitHub Actions
does this); `build.sh` fetches it from the latest successful run. `NO_PDFIUM=1` and `NO_FFMPEG=1` make a
Lite build.

`tests/run_tests.sh` converts every sample in `tests/corpus` to every format and through every tool, and
checks the results. `tests/dragtest.cpp` tests the wheel with real drags (it moves the mouse); results
of the first run are in [tests/phase1-results.md](tests/phase1-results.md).

## Licence
Roda is free software under the [MIT licence](LICENSE). The licences of the code it uses are in
[THIRD_PARTY.md](THIRD_PARTY.md). Portions of this software are copyright © The FreeType Project
(www.freetype.org). All rights reserved.
