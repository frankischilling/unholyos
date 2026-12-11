# Host TOSZ tools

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
