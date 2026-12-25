#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the packet indexer with synthetic ffprobe output, without media files."""
import hashlib
import json
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import index_avc_packets as av


def config(data):
    return dict(extradata="00000000: " + data, extradata_size=len(bytes.fromhex(data)))


class PacketIndex(unittest.TestCase):
    # A full source can be large. Only the byte range needed for a preview
    # has to fit within the four-MiB transfer limit.
    raw = bytes(4 * 1024 * 1024 + 1)
    digest = hashlib.sha256(raw).hexdigest()

    def setUp(self):
        self.streams = [
            dict(index=0, codec_name="h264", codec_tag_string="avc1", profile="High",
                 width=480, height=270, pix_fmt="yuv420p", field_order="progressive",
                 nal_length_size="4", r_frame_rate="60000/1001", time_base="1/90000",
                 start_pts=2970, **config("0164 0029 ffe1 0002 6780 0100 0268 80")),
            dict(index=1, codec_name="aac", codec_tag_string="mp4a", profile="LC", channels=2,
                 sample_rate="48000", time_base="1/48000", start_pts=576,
                 **config("1190 56e5 00")),
            dict(index=2, codec_name="ac3", codec_tag_string="ac-3", channels=2,
                 sample_rate="48000"),
        ]
        self.video = [dict(stream_index=0, flags="K_" if i == 0 else "__",
                           pts=2970 + round(i * 1501.5), pos=100 + 262144 + i, size=1)
                      for i in range(620)]
        self.video[0].update(pos=100, size=262144)
        self.audio = [dict(stream_index=1, pts=576 + i * 1024, pos=300000 + i, size=1)
                      for i in range(512)]
        self.other = [dict(stream_index=2, pts=0, pos=350000, size=64)]

    def index(self):
        responses = [json.dumps(dict(streams=self.streams)),
                     json.dumps(dict(packets=self.video + self.audio + self.other))]
        with patch.object(Path, "read_bytes", return_value=self.raw), \
                patch.object(av.subprocess, "check_output", side_effect=responses):
            return av.index(Path("fixture.mp4"), self.digest)

    def test_delayed_audio_and_alternate_track(self):
        item = self.index()
        self.assertEqual(item["video"][0], (100, 262144, 2))
        self.assertEqual(item["skip"], -576)
        self.assertEqual(item["asc"], bytes.fromhex("119056e500"))
        self.assertEqual(len(item["audio"]), 480)
        self.assertEqual(item["length"], 300480)
        self.assertEqual(item["digest"], hashlib.sha256(self.raw[:300480]).digest())

    def test_video_only(self):
        del self.streams[1:]
        self.other.clear()
        with self.assertRaisesRegex(ValueError, "unknown packet track"):
            self.index()
        self.audio.clear()
        for width, height in [(512, 384), (528, 360), (542, 360), (636, 480), (640, 360)]:
            with self.subTest(width=width, height=height):
                self.streams[0].update(width=width, height=height)
                item = self.index()
                self.assertEqual((item["rate"], item["skip"], item["asc"], item["audio"]),
                                 (0, 0, b"", []))
                offset, size, _ = item["video"][-1]
                self.assertEqual(item["length"], offset + size)
        self.assertEqual(av.packed_packets([], False), b"")
        with self.assertRaises(ValueError):
            av.packed_packets([], True)
        with patch.dict(item, rate=48000), self.assertRaisesRegex(ValueError, "missing audio"):
            av.packet_table([item])
        self.streams[0].update(width=642, height=480)
        with self.assertRaisesRegex(ValueError, "unsupported AVC"):
            self.index()

    def test_present_audio_track_needs_packets(self):
        self.audio.clear()
        with self.assertRaisesRegex(ValueError, "missing first keyframe or audio"):
            self.index()

    def test_pinned_aac_clock(self):
        for digest, steps in av.AAC_CLOCK_STEPS.items():
            pts = -1024
            packets = []
            for i in range(962):
                packets.append(dict(pts=pts))
                pts += 1024 + dict(steps).get(i+1, 0)
            self.assertTrue(av.audio_clock_ok(packets, 96000, 1024, digest))
            self.assertFalse(av.audio_clock_ok(packets, 48000, 1024, digest))
            self.assertFalse(av.audio_clock_ok(packets, 96000, 1024, self.digest))
            packets[steps[0][0]]["pts"] += 1
            self.assertFalse(av.audio_clock_ok(packets, 96000, 1024, digest))

    def test_audio_priming(self):
        self.streams.pop()
        self.other.clear()
        self.streams[1].update(start_pts=0, **config("1190"))
        for i, packet in enumerate(self.audio):
            packet["pts"] = (i - 1) * 1024
        self.audio[0]["side_data_list"] = [dict(skip_samples=1024)]
        self.assertEqual(self.index()["skip"], 1024)
        self.audio[0]["side_data_list"].clear()
        with self.assertRaisesRegex(ValueError, "priming"):
            self.index()
        self.audio[0].update(pts=-32768, side_data_list=[dict(skip_samples=32768)])
        with self.assertRaisesRegex(ValueError, "priming"):
            self.index()

    def test_source_identity_and_truncation(self):
        self.raw = self.raw[:300479]
        with self.assertRaisesRegex(ValueError, "hash"):
            self.index()
        self.digest = hashlib.sha256(self.raw).hexdigest()
        with self.assertRaisesRegex(ValueError, "prefix"):
            self.index()

    def test_invalid_streams_and_timing(self):
        for target, key, bad in [
            (self.streams[0], "field_order", "tt"),
            (self.streams[0], "extradata", "00000000: 0164 0029 ffe1 00ff 6780 0100 0268 80"),
            (self.streams[1], "codec_name", "ac3"),
            (self.streams[1], "extradata", "00000000: 1190 56e5 01"),
            (self.streams[1], "start_pts", 0),
            (self.streams[2], "codec_name", "aac"),
            (self.other[0], "stream_index", 3),
            (self.video[0], "flags", "__"),
            (self.video[2], "pts", self.video[2]["pts"] + 2),
            (self.video[2], "pts", self.video[1]["pts"]),
            (self.audio[1], "pts", self.audio[1]["pts"] + 2),
            (self.video[0], "size", 262145),
            (self.video[1], "pos", 101),
            (self.audio[479], "pos", 4 * 1024 * 1024),
        ]:
            with self.subTest(key=key, value=bad), patch.dict(target, {key: bad}):
                with self.assertRaises(ValueError):
                    self.index()
        self.streams.append(self.streams[-1])
        with self.assertRaisesRegex(ValueError, "track count"):
            self.index()


if __name__ == "__main__":
    unittest.main()
