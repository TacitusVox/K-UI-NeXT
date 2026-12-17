# Dreamcast preview decoder dependencies

The full KUP and matching SD distribution include the H.264 decoder and
offline quick guides. They live at `KUI/assets/preview.kav` and
`KUI/assets/guides/*.kdm` in the selected software version. The updater
manages these files with the GUI. Downloaded media stays in the user's
shared cache. The Dreamcast handles conversion itself.

## Distribution builds

Both `tools/build_distribution_gui.sh --nightly` and `--candidate` use the
reviewed files under `resources/distribution/assets`. Their SHA-256 values
are pinned in `config/distribution.json`. Staging reproduces the packet
tables with the host C compiler, checks the guide keys, then generates
`avc_verified.h` from the reviewed module. Packaging checks the linked
GUI for both module digests, the managed paths and the guide table.
Ordinary releases need no FFmpeg build, original videos, fonts or Pillow.

When updating the decoder, qualify a new module as described below.
For new guides, update `config/quick-guides.json` and
`src/apps/quick_guides.inc`, then run `python3 tools/build_quick_guides.py
/path/to/empty-folder`. Review the generated pages. Replace the relevant
distribution files and their manifest hashes together. Run
`python3 tests/test_stage_distribution.py` and
`python3 tests/test_software_distribution.py` before packaging.

## Decoder development

Direct Makefile.dc builds still support `KUI_AVC_PREVIEWS=0` and
`KUI_AVC_PREVIEWS=1`. Leave `KUI_AVC_PIN_DIR` unset for a local decoder build.

From the repository root with the project toolchain installed, run

```sh
source .deps/kos/environ.sh
bash tools/build_avc_libs.sh sh4
python3 tools/link_avc_module.py .deps/avcodec6
```

For an offline build, place the original `ffmpeg-7.1.4.tar.xz` in
`.deps/avcodec6/` before invoking the build script. The script checks
the same SHA-256 for both downloaded and pre-positioned archives. It
requires Bash, GNU make, GNU patch, tar, xz, sha256sum and curl for
downloads. The optional second argument selects a different dependency
cache. Use a path without spaces as required by FFmpeg's build system.
Set `JOBS` to control parallel compilation.

The build exports the two static archives under the target's
`libavcodec` and `libavutil` directories, generated headers and
`stack.su` with the compiler's frame sizes. Unused archive members
and functions are removed at module link time. The report includes
discarded routines and lists each frame separately. Check the linked
symbols and call chains when evaluating stack use.

For the matching native libraries use `bash tools/build_avc_libs.sh host`.
The [source catalogue](catalog.json) lists all 203 MP4 files by key,
provider path, SHA-256 and release names. The default base is
`https://archive.org/download/`. Entries marked `culturejv` use the
pinned public directory on `https://filedn.eu/`. URL-encode each
path component separately, preserving slashes. See the
[preview test notes](../../docs/gui-ten-previews.md) for credits and the
two labeled sample clips. Keep the
originals outside Git as `KEY.mp4`. The GUI and decoder use the same table
order. Preserve that order when adding new entries.

The linker calls a little-endian host C compiler (`cc`) to package
the checked-in metadata. It keeps the executable and relocation table
at the start of `preview.kav`. A directory of 40-byte entries follows.
Each entry has a little-endian offset relative to the end of the directory,
a length and a SHA-256 for that recording's page. The page contains codec
parameters, a source digest, configuration and packet data, and a URL.
The GUI verifies the directory and the selected page before contacting
the provider. It verifies the executable separately before relocation.
Only the selected page stays beside the decoder. Cached previews skip
all three reads.

The 24 kHz MP3 test compares 160,000 output samples with the original
stereo audio decoded by stock FFmpeg. It recomputes the 7 kHz filter
and half-sample rounding in double precision. The 16-bit maximum error
is two units. FFmpeg's default resampler uses different sample positions,
so its correlation is reported separately for MP3.

To refresh the generated headers, run `python3 tools/index_avc_packets.py
/path/to/fixtures` with ffprobe installed, then rebuild the module and GUI.
To check the existing files and exercise the native decoder and installer,
run the following command after building both libraries and the module.

```sh
make -f Makefile -f config/media-avc/test.mk test-avc AVC_FIXTURES=/path/to/fixtures
```

See [FFmpeg notices](../../LICENSES/FFmpeg-AVC.txt) for source and
license information.

## Scope of the local patch

Only the selected release and decoder set are supported. The module is
single threaded. A single worker owns the libraries for each conversion.
There is no registry of third-party plugins and no network or container
access from these libraries. The K-UI caller supplies the indexed packets.

- The H.264 parser rejects other bit depths and chroma formats before
  publishing a sequence parameter set. Dequantization tables then need
  only QP 0 through 51. The optional H.274 film-grain synthesis database
  is omitted. Encoded pixels, reference pictures and normal input
  padding are retained. A bounded slice swap avoids a large stack copy.
- The largest static variable-length code table in these decoders
  has 289 entries. A 320-entry buffer covers it. AAC uses only float
  MDCT requests up to 1,024 samples. The transform initializer rejects
  other requests before selecting the reduced tables. The final AAC
  cube-root lookup table is generated directly.
- Only codec defaults and explicit context fields are used. Codec
  option dictionaries and bitstream-filter strings are rejected. The
  decoding module has no terminal logger.
- FFmpeg's generic C backend works on little-endian SH-4. Its configure
  warning about the unknown architecture is expected. The build checks
  that unaligned fast loads and multithreading remain disabled there.

The current test uses the floating-point MP3 decoder for indexed stereo
24 kHz tracks, and adds 96 kHz stereo AAC and 25 fps video. The FFmpeg
patch excludes fixed-point MPEG audio objects from this private build.
It retires unused second-list motion data on completed progressive I/P
pictures and pictures retained only for display. The GUI verifies the
exact decoder and source hashes. The generator encodes per-track gaps
and sizes as unsigned LEB128, with a zigzag-coded frame-order delta for
video. The decoder reads the index sequentially in constant space.
