#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Regenerate the preview tables from the pinned originals.

Usage: python3 tools/index_avc_packets.py DIRECTORY [--check]
DIRECTORY contains the original MP4s named after their keys, e.g.
T2202M.mp4. ffprobe is needed only when refreshing the checked-in tables.
The files themselves, decoded media and per-packet payloads stay out of Git.
"""
import argparse
from fractions import Fraction
import hashlib
import json
from math import ceil
from pathlib import Path
import re
import subprocess
from urllib.parse import quote

DEST = Path(__file__).resolve().parents[1] / "src" / "preview_avc"
# Stable numeric IDs shared by the GUI and the on-demand decoder, in order.
CATALOG = json.loads((DEST.parents[1] / "config/media-avc/catalog.json").read_text(encoding="utf-8"))
ORIGINALS = [(entry["key"], entry["sha256"]) for entry in CATALOG]
WINDOW = Fraction(41, 4)  # Ten seconds plus a quarter second for frame reordering.

# Two pinned 96 kHz AAC captures have tiny muxer clock corrections. These
# are exact changes to packet spacing in samples, within WINDOW only.
# Decoding contiguous 1024-sample frames differs by at most 28/96000 s.
AAC_CLOCK_STEPS = {
    # Jimmy White's 2 - Cueball
    "a3a691d0e83e14dfb6793acc8e7a8c824532bdac492e05601eeaeaffa5946d55":
        [(798, 4), (808, -4), (817, 4), (826, -4), (836, 4), (845, -4)],
    # Musapey's Choco Marker
    "72538da05aa5c8f99a9d6bc0239bb045ed0dbfe13fdee2edce637365f463e641":
        [(283, 8), (639, 12), (911, 8)],
}


def audio_clock_ok(packets, rate, samples, digest):
    if rate == 96000 and digest in AAC_CLOCK_STEPS:
        steps = [(i, p["pts"] - prev["pts"] - samples)
                 for i, (prev, p) in enumerate(zip(packets, packets[1:]), 1)
                 if p["pts"] - prev["pts"] != samples]
        return steps == AAC_CLOCK_STEPS[digest]
    return all(abs(p["pts"] - packets[0]["pts"] - i * samples) <= 1 for i, p in enumerate(packets))


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def extradata(stream):
    # Keep the hex column only. avcC and AudioSpecificConfig do not include
    # frame data. The decoder copies them into buffers with its own padding.
    data = bytes.fromhex("".join(line[10:49] for line in stream["extradata"].splitlines()))
    require(len(data) == stream["extradata_size"] and 0 < len(data) <= 64,
            "invalid codec configuration")
    if stream["codec_name"] == "aac":
        # Stereo AAC-LC. The optional sync extension explicitly signals
        # that SBR is absent. Its final zero is part of the configuration.
        stereo = {44100: b"\x12\x10", 48000: b"\x11\x90", 96000: b"\x10\x10"}[int(stream["sample_rate"])]
        require(data in (stereo, stereo + b"\x56\xe5\x00"), "unexpected AAC configuration")
    else:
        # Our avcC records have four-byte NAL lengths, a single SPS and
        # a single PPS. Check both embedded lengths before indexing them.
        sps_end = 8 + int.from_bytes(data[6:8], "big")
        pps_start = sps_end + 3
        pps_end = pps_start + int.from_bytes(data[sps_end + 1:pps_start], "big")
        require(data[0] == 1 and data[4:6] == b"\xff\xe1" and 8 < sps_end
                and pps_start < pps_end == len(data) and data[sps_end] == 1
                and data[8] & 31 == 7 and data[pps_start] & 31 == 8 and data[-1],
                "invalid AVC configuration")
    return data


def index(path, digest):
    raw = path.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == digest, f"unexpected MP4 hash for {path.name}")

    def probe(*args):
        return json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-of", "json", *args, path]))

    streams = probe("-show_streams", "-show_data")["streams"]
    require(len(streams) in (1, 2, 3), "unexpected MP4 track count")
    video = streams[0]
    audio = streams[1] if len(streams) > 1 else None
    require(video["index"] == 0 and video["codec_name"] == "h264"
            and video["codec_tag_string"] == "avc1" and video["profile"] in ("Main", "High")
            and video["pix_fmt"] == "yuv420p" and video["field_order"] == "progressive"
            and int(video["nal_length_size"]) == 4
            and (video["width"], video["height"]) in {
                (320, 240), (436, 360), (480, 270), (480, 360), (512, 384), (528, 360),
                (542, 360), (636, 480), (640, 360), (640, 480)},
            "unsupported AVC video track")
    fps = Fraction(video["r_frame_rate"])
    require(fps in {25, 30, 60, Fraction(24000, 1001), Fraction(60000, 1001), Fraction(2997, 100)},
            "unexpected frame rate")
    # Only a single video track can omit sound. Never downgrade an
    # unsupported track or an incomplete timeline to a silent preview.
    rate = skip = 0
    asc = b""
    if audio is not None:
        # Both MPEG-2 Layer III and AAC-LC can carry the mp4a tag. The module
        # selects MP3 only at 24 kHz and expects exactly one frame per packet.
        mp3 = audio["codec_name"] == "mp3"
        require(audio["index"] == 1 and audio["codec_tag_string"] == "mp4a" and audio["channels"] == 2
                and (mp3 or (audio["codec_name"] == "aac" and audio["profile"] == "LC")),
                "expected stereo AAC-LC or MP3 on track 1")
        rate = int(audio["sample_rate"])
        require((rate == 24000 if mp3 else rate in {44100, 48000, 96000})
                and Fraction(audio["time_base"]) == Fraction(1, rate),
                "unexpected audio clock")
        samples = 576 if mp3 else 1024
        if not mp3:
            asc = extradata(audio)
    if len(streams) == 3:
        # Ducati World also carries a redundant AC-3 track. Only the AAC
        # track above is indexed for the SH-4 decoder.
        alt = streams[2]
        require(alt["index"] == 2 and alt["codec_name"] == "ac3" and alt["codec_tag_string"] == "ac-3"
                and alt["channels"] == 2 and int(alt["sample_rate"]) == rate == 48000,
                "unexpected alternate track")
    packets = probe("-show_entries", "packet=stream_index,pts,pos,size,flags:packet_side_data=skip_samples")["packets"]
    require(all(0 <= p["stream_index"] < len(streams) for p in packets), "unknown packet track")
    v = [p for p in packets if p["stream_index"] == 0]
    a = [p for p in packets if p["stream_index"] == 1]
    require(v and "K" in v[0]["flags"] and (audio is None or a), "missing first keyframe or audio")
    # The first picture can start between frame boundaries. Keep the
    # nearest frame index for its lead-in. Check the actual cadence against
    # the unrounded origin, allowing one tick for muxer rounding.
    tick = Fraction(video["time_base"])
    origin = v[0]["pts"]
    require(0 < tick <= 1 / fps and origin == video["start_pts"] and origin >= 0,
            "invalid video clock or start")
    pts = [round(p["pts"] * tick * fps) for p in v]
    start = pts[0]
    require(start in (0, 1, 2), "unexpected video lead-in")
    # The end of an original can have dropped frames outside our window.
    # Select a decode-order prefix covering every required display time.
    require(any(frame >= WINDOW * fps for frame in pts), "short source")
    n = 1 + max(i for i, frame in enumerate(pts) if frame < WINDOW * fps)
    require(n <= 640 and max(pts[:n]) < 640, "excessive video reorder depth")
    require(sorted(t for t in pts[:n] if t < WINDOW * fps) ==
            list(range(start, ceil(WINDOW * fps)))
            and all(abs(p["pts"] - origin - (frame - start) / fps / tick) <= 1
                    for p, frame in zip(v[:n], pts)),
            "incomplete or variable frame rate video")
    if audio is not None:
        # A negative packet PTS signals encoder priming. For a positive first
        # PTS the audio starts late and the decoder pads the gap with silence.
        skip = -a[0]["pts"]
        priming = sum(t.get("skip_samples", 0) for t in a[0].get("side_data_list", []))
        # The decoder pads at most one partial PCM block. No delayed MP3
        # starts are needed, and 3000 samples at 24 kHz exceed that block.
        require((0 if mp3 else -3000) <= skip <= 32767 and max(0, skip) == priming
                and audio["start_pts"] == max(0, -skip), "unexpected audio priming or delay")
        a = [p for p in a if p["pts"] < WINDOW * rate]
        require(len(a) <= (1024 if rate == 96000 else 512) and len(a) * samples >= WINDOW * rate + skip and
                not any(t.get("skip_samples", 0) for p in a[1:] for t in p.get("side_data_list", [])) and
                audio_clock_ok(a, rate, samples, digest),
                "incomplete audio timeline")
    end = 0
    for p in sorted(v[:n] + a, key=lambda x: int(x["pos"])):
        offset, size = int(p["pos"]), int(p["size"])
        require(offset >= end and 0 < size <= 262144, "invalid packet span")
        end = offset + size
    require(end <= min(len(raw), 4 * 1024 * 1024), "preview prefix outside bounds")
    return dict(length=end, digest=hashlib.sha256(raw[:end]).digest(), fps=fps, rate=rate,
                width=video["width"], height=video["height"], skip=skip,
                avcc=extradata(video), asc=asc,
                video=[(int(p["pos"]), int(p["size"]), frame) for p, frame in zip(v[:n], pts)],
                audio=[(int(p["pos"]), int(p["size"]), 0) for p in a])


def header(name):
    return f"""/* Generated by tools/index_avc_packets.py. */
#ifndef KUI_AVC_{name}_H
#define KUI_AVC_{name}_H
#include <stdint.h>

#define KUI_AVC_SOURCE_COUNT {len(ORIGINALS)}u
"""


def octets(data):
    return "{" + ",".join(f"0x{x:02x}" for x in data) + "}"


def source_url(entry):
    base = "https://filedn.eu/" if entry.get("provider") == "culturejv" else "https://archive.org/download/"
    return base + quote(entry["path"])


def gui_table(items):
    out = header("SOURCES") + """
static const struct kui_avc_source {
    const char *key;
    uint32_t prefix_bytes;
    uint8_t sha256[32];
} kui_avc_sources[KUI_AVC_SOURCE_COUNT] = {
"""
    for (key, _), item in zip(ORIGINALS, items):
        out += '    {"%s", %u, %s},\n' % (key, item["length"], octets(item["digest"]))
    out += "};\nstatic const char *const kui_avc_urls[KUI_AVC_SOURCE_COUNT] = {\n"
    out += "".join(f"    {json.dumps(source_url(entry))},\n" for entry in CATALOG)
    return out + "};\n#endif\n"


def route_table(items):
    from index_internet_extras import cover_names, hash_name

    # The same ID must select the same URL, hash, and decoder packet index.
    names = set(cover_names(DEST.parent / "apps/internet_cover_catalog.inc"))
    # These supplemental PAL releases are matched in internet_cover.c.
    names.add("Dreamon Volume 4 (Europe) (En,Fr,De,Es)")
    names.add("Flintstones, The - Viva Rock Vegas (Europe) (En,Fr,De,Es,It) (Proto)")
    hashes = {hash_name(name): name for name in names}
    require(len(hashes) == len(names), "cover name hash collision")
    require(0 < len(CATALOG) == len(items) <= 255, "invalid catalogue size")
    routes = {}
    keys, paths = set(), set()
    for i, entry in enumerate(CATALOG):
        key, path = entry["key"], entry["path"]
        require(re.fullmatch(r"[a-zA-Z0-9-]+", key) and key not in keys, "invalid or duplicate key")
        require(path not in paths and path.endswith(".mp4") and "/" in path and
                path.isascii() and path.isprintable() and "\\" not in path and
                all(part not in ("", ".", "..") for part in path.split("/")), "invalid or duplicate path")
        keys.add(key)
        paths.add(path)
        directory, filename = path.rsplit("/", 1)
        provider = entry.get("provider", "archive")
        if provider == "culturejv":
            # Pinned, public ScreenScraper clips linked by Culture JV. No
            # arbitrary hosts or extra directories in the generated routes.
            require(directory == "lGIV3VPPAjx7ayc4hqhxCLu/games/Dreamcast/videos",
                    "unexpected Culture JV video directory")
            base = "https://filedn.eu/"
        else:
            require(provider == "archive", "unknown video provider")
            base = "https://archive.org/download/"
        prefix = base + quote(directory) + "/"
        require(len(prefix + quote(filename)) < 768, "oversize URL")
        require(source_url(entry) == prefix + quote(filename), "invalid path encoding")
        require(entry["releases"], f"unused source: {key}")
        for name in entry["releases"]:
            h = hash_name(name)
            require(name in names and h not in routes, f"unknown or repeated release: {name}")
            routes[h] = i
    out = header("ROUTES") + "\nstatic const struct { uint32_t release; uint8_t source; } avc_releases[] = {\n"
    out += "".join("    {0x%08xu, %d},\n" % row for row in sorted(routes.items()))
    return out + "};\n#endif\n"


def packed_packets(packets, video):
    """Per track, encode gap after the last packet, size and optional PTS delta."""
    data = bytearray()

    def number(value):
        require(0 <= value < (1 << 28), "packet field overflow")
        while value >= 128:
            data.append(128 | (value & 127))
            value >>= 7
        data.append(value)

    end = 0
    for i, (offset, size, pts) in enumerate(packets):
        require(0 < size <= 262144 and 0 <= pts < 4096, "packet size or PTS overflow")
        number(offset - end)
        number(size)
        if video:
            delta = pts - i
            number(2*delta if delta >= 0 else -2*delta-1)
        end = offset + size
    require((data or not video) and len(data) < 65536, "packet table length overflow")
    return data


def packet_table(items):
    out = header("PACKETS") + """
#include "clip.h"
"""
    rows = []
    for i, item in enumerate(items):
        out += f"\n/* {ORIGINALS[i][0]} */\n"
        for name in ("avcc", "asc"):
            out += f"static const uint8_t kui_{name}_{i}[] = {octets(item[name] or bytes(1))};\n"
        lengths = []
        for name in ("video", "audio"):
            data = packed_packets(item[name], name == "video")
            lengths.append(len(data))
            if not data:
                # Keep the C array non-empty without emitting any page bytes.
                require(not item["rate"] and not item["asc"] and not item["skip"], "missing audio")
                data = bytes(1)
            out += f"static const uint8_t kui_{name}_{i}[] = {{\n"
            for j in range(0, len(data), 24):
                out += "    " + ",".join(map(str, data[j:j+24])) + ",\n"
            out += "};\n"
        fps = item["fps"]
        values = [item["length"], fps.numerator, fps.denominator, item["rate"], item["width"],
                  item["height"], len(item["video"]), len(item["audio"]), item["skip"],
                  len(item["avcc"]), len(item["asc"]), item["video"][0][2], *lengths]
        rows.append("    {" + ", ".join(map(str, values)) +
                    f",\n     kui_avcc_{i}, kui_asc_{i}, kui_video_{i}, kui_audio_{i}}},\n")
    out += "\nstatic const struct kui_avc_clip kui_avc_clips[KUI_AVC_SOURCE_COUNT] = {\n"
    return out + "".join(rows) + "};\n#endif\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    items = []
    for key, digest in ORIGINALS:
        item = index(args.directory / f"{key}.mp4", digest)
        items.append(item)
        print(key, item["length"], item["digest"].hex(), len(item["video"]), len(item["audio"]))
    for name, render in (("avc_routes.h", route_table), ("avc_sources.h", gui_table),
                         ("avc_packets.h", packet_table)):
        path = DEST / name
        table = render(items).encode("ascii")
        if args.check:
            require(path.read_bytes() == table, f"stale {name}")
        else:
            path.write_bytes(table)


if __name__ == "__main__":
    main()
