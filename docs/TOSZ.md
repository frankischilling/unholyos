# Linux host tools

## Files on the DVD

The guest's `Downloads/Linux` directory contains Terry A. Davis's
V5.03 copies of `TOSZ`, `TOSZ.CPP`, `gw` and `make_tosz`. The build
copies `gw` from Supplemental 1, which has the same bytes. The other
three come from [Linux/Fixtures/Downloads/Linux](../Linux/Fixtures/Downloads/Linux).
The build treats them as files to distribute. It never executes them.
The commands below use the C++20 tools built from this repository.
The [distribution check](RewriteAudit.md#distribution-files) compares the
original downloads with the installed files.

## Random words and passages

`make host-tools` builds C++20 versions of Terry A. Davis's Linux
commands. Each accepts an optional text file as its first argument.

| Command | Output |
| --- | --- |
| `build/Linux/GodWords` | 10 words |
| `build/Linux/GodWords100` | 100 words |
| `build/Linux/gw` or `build/Downloads/Linux/gw` | 32 words |
| `build/Linux/GodPassage` | A line number and up to 16 lines of text |

The word commands sample lines from `/usr/share/dict/words` without
replacement. If that file is missing, they use the copy of Supplemental 1's
`Sup1Words/LinuxDict.TXT` next to the executable. Two identical lines
can both appear in the output. Each word ends with a space.

`GodPassage` looks for `Bible.TXT` in the current directory. The original
script tried to download a missing file. The port reads the bundled
`Misc/Bible.TXT` copy offline and skips the download messages. The
number after `Line` tells you how many lines to count back from the end.
It ranges from 1 to 100,000. For example, `Line 3:` prints the final
three lines of a longer file. Run `make test-god-text` to check these
commands.

## TOSZ

Use `make Linux/make_tosz` or `make Downloads/Linux/make_tosz` to
build either utility on its own. These targets replace the two
`make_tosz` scripts and keep the compiler's normal executable permissions.

`make host-tools` builds `build/Linux/TOSZ` and `build/Downloads/Linux/TOSZ` (or the corresponding paths under `BUILD`). Both are C++20 implementations of the respective TempleOS host utilities. They share the kernel archive decoder and host recording conversion code; no prebuilt reference executable is required to build or run them.

```sh
build/Linux/TOSZ input.HC.Z output.HC
build/Linux/TOSZ -ascii input.HC.Z output.txt
build/Linux/TOSZ -bmp 'VID%03d.MV' VIDEO.MP4
build/Linux/TOSZ -snd 'AUD%03d.SND' AUDIO.MP4
build/Linux/TOSZ -mp4 'VID%03d.MV' 'AUD%03d.SND' MOVIE.MP4
build/Downloads/Linux/TOSZ -mp4 'VID%03d.MV' AUDIO.AU MOVIE.MP4
```

Archive expansion does not require FFmpeg. Media conversion uses an installed FFmpeg with H.264 and AAC support. The video path reconstructs the original 640×480 palette-indexed canvas, clips signed delta rectangles, preserves the frame clock across numbered MV segments and produces RLE4 BMP inputs. The Downloads variant converts nine-byte AU note events to big-endian 16-bit SND PCM using the exact note-frequency constants from the pinned reference source. The original frame rate and 24 kHz encoded audio rate are retained.

Explicit archive output names are honored without deleting the source; the original root utility had a duplicated argument-parsing branch which could disregard the requested destination. Implicit `.Z` expansion removes the archive only after publishing the decoded output. Malformed archives and recordings fail instead of accessing memory beyond their bounds. Conversion uses a unique temporary directory, argument-vector process execution and publishes the final result only after successful encoding. The encoded MP4 bytes depend on the installed FFmpeg version.

## Regression coverage

`make test-tosz` runs the same archive, frame-clock, clipping, palette, RLE4, note-event, standalone media mode and failed-encoder publication checks with either supported host compiler. Tests capture the exact data passed to a controlled encoder process, independently of the local FFmpeg installation. The optional two final arguments to `TestTOSZ` run the original pinned host executables against the same fixtures:

```sh
build/Linux/TestTOSZ build/Linux/TOSZ build/Downloads/Linux/TOSZ \
  Linux/Fixtures/StartOS.HC.Z Linux/Fixtures/KDbg.HC.Z \
  /path/to/TempleOS/Linux/TOSZ /path/to/TempleOS/Downloads/Linux/TOSZ
```

Against reference commit `c26482bb6ad3f80106d28504ec5db3c6a360732c`, the four BMP frames and the SND input compare byte-for-byte. The expected FNV-1a values are `7a3ecfb8ba43be3b`, `2470e55b7820f4a3` (twice), `855b2aeab4b20b83`, and `182b7dd5e9814aad` for audio. Both GCC and Clang tests enforce these values. A real FFmpeg conversion was also inspected with FFprobe: H.264 at 640×480 and 30000/1001 fps, with AAC at 24 kHz.

This implements the host converters, not guest-native compilation of these tools or a byte-identical MP4 encoding across different FFmpeg versions.
