#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Held frames in a phone clip, as in docs/bgframe-result.md.

    python3 clip_holds.py CLIP.mp4 [THRESHOLD] [START_S END_S]

Every frame against the one before it, grey at 320x180, mean absolute
difference. A frame below THRESHOLD (default 0.7) is held. A phone-skipped
gap (more than 1.5 x the median frame time) is not a held frame: the diff
across it is still compared. Prints every held run of 3 frames or more
inside [START_S, END_S], with motion on both sides, its start, frames and
ms (frames x 16.68 ms), then the window's frames, held frames and longest
run.
"""
import subprocess, sys
import numpy as np

W, H = 320, 180


def frames(path):
    pts = subprocess.run(['ffprobe', '-v', 'error', '-select_streams', 'v:0', '-show_entries', 'frame=pts_time',
                          '-of', 'csv=p=0', path], capture_output=True, text=True, check=True).stdout.split()
    pts = [float(p.strip(',')) for p in pts if p.strip(',')]
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', path, '-vf', f'scale={W}:{H}', '-fps_mode', 'passthrough',
                          '-pix_fmt', 'gray', '-f', 'rawvideo', '-'], capture_output=True, check=True).stdout
    img = np.frombuffer(raw, np.uint8).reshape(-1, H, W)
    n = min(len(pts), len(img))
    return np.array(pts[:n]), img[:n]


def main():
    path = sys.argv[1]
    thr = float(sys.argv[2]) if len(sys.argv) > 2 else 0.7
    t, img = frames(path)
    lo, hi = (float(sys.argv[3]), float(sys.argv[4])) if len(sys.argv) > 4 else (t[0], t[-1])
    d = np.array([np.abs(img[i].astype(np.int16) - img[i - 1]).mean() for i in range(1, len(img))])
    tt = t[1:]
    held = d < thr
    frame = float(np.median(np.diff(t)))
    print(f'{path}: {len(t)} frames, {t[-1]-t[0]:.2f} s, median frame {frame*1000:.2f} ms, '
          f'gaps {int((np.diff(t) > 1.5 * frame).sum())}, threshold {thr}')
    sel = (tt >= lo) & (tt <= hi)
    idx = np.nonzero(sel)[0]
    runs, i = [], idx[0] if len(idx) else 0
    while len(idx) and i <= idx[-1]:
        if held[i]:
            j = i
            while j + 1 < len(held) and held[j + 1]:
                j += 1
            bounded = i > 0 and not held[i - 1] and j + 1 < len(held) and not held[j + 1]
            runs.append((tt[i], j - i + 1, bounded))
            i = j + 1
        else:
            i += 1
    for start, n, bounded in runs:
        if n >= 3:
            print(f'  run at {start:7.2f} s: {n:3d} frames ({n*16.68:5.0f} ms){"" if bounded else " (window edge)"}')
    longest = max([n for _, n, b in runs if b] or [0])
    print(f'window {lo:.2f}-{hi:.2f} s: {int(sel.sum())} frames, {int(held[sel].sum())} held '
          f'({100*held[sel].mean():.0f}%), longest bounded run {longest} frames ({longest*16.68:.0f} ms)')
    hist = np.histogram(d[sel], bins=[0, .2, .4, .6, .7, .8, 1, 1.5, 2, 3, 5, 100])
    print('  diff histogram', list(zip([round(b, 1) for b in hist[1][:-1]], hist[0].tolist())))


if __name__ == '__main__':
    main()
