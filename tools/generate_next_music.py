#!/usr/bin/env python3
"""Render the eight longer K-UI menu pieces from their scores.

There are no sample, sound bank or MIDI inputs. The composition and recording
may be used, modified and redistributed without additional restrictions to
the extent rights exist in the generated material. The script is GPL-3.0-only.

Run with Python 3.10+, NumPy and SciPy. Only the optional regeneration step
needs these packages. The console plays the committed Yamaha ADPCM files.
"""
# SPDX-License-Identifier: GPL-3.0-only
import argparse
from dataclasses import dataclass
from functools import lru_cache
from pathlib import Path
import wave

import numpy as np
from scipy import signal

from generate_menu_music import ROOT, encode_adpcm

RATE = 22050
TAU = 2 * np.pi


@dataclass(frozen=True)
class Song:
    title: str
    seconds: int
    key: int  # MIDI note of the tonic
    form: str
    voice: str
    swing: float
    gain: float  # Calibrated to -21 LUFS integrated after Yamaha encoding
    verse: tuple[str, str]
    chorus: tuple[str, str]
    bridge: tuple[str, str]

    @property
    def slug(self):
        return self.title.lower().replace(" ", "-")


# Every section is eight bars. I and O reprise the verse as an introduction
# and coda. R adds a second voice to the returning chorus. Each digit on the
# first line is a diatonic chord root. Below, one character = one eighth note,
# 1 = tonic, 8 = octave, a..c = 10..12, - = sustain, . = rest.
SONGS = (
    Song("Midnight Express", 120, 60, "IVCBRO", "haze", 0, 0.490,
         ("64156425",
          "..3-56-8 7-65-3-- .23-5--3 2---.235 6--858-9 a-98--65 4-3-26-- 5---.532"),
         ("41564156",
          "8---a98- .5-3-5-8 9--7-59- 8--36--- a---cba- 8-59-8-- 7--5-32- 3-------"),
         ("23463245",
          "2----.46 5---.... 6---8--a 9-8----- .7-5-32- 4------- .6-8-a-- 9---7---")),
    Song("Shibuya Rain", 110, 58, "IVBCR", "tines", .18, 0.575,
         ("25164362",
          "...4-6-8 .7--5.32 3--5-2.. .1---.3- .6-5.3-1 ..2-37-- .8-5-63- 2-----.."),
         ("43251425",
          ".8--65-3 ..7-5--3 .4--68-6 5---.2-3 .5--8-.9 a--6-5.. .4-2.64- 2----..."),
         ("62634125",
          "6----..5 4-2----- ..1--.3- 5----... .6-8-.a- 9-8--.53 4---.2-- .5---...")),
    Song("Electric Summer", 105, 62, "ICVBCRO", "brass", .03, 0.473,
         ("15461245",
          "35-3.58- 7--52-35 6-6-5.43 3---.12- 35-3.58- 9--68-46 85-64-32 5---.235"),
         ("45164531",
          "8-6.8-a- 9--57-59 a-58-3-5 6--.35-6 8-6.8-a- b--9-759 c-a.7-5- 8---.5-3"),
         ("26342455",
          "4--6-8-9 a---9-8- 7--5.235 6---.... 4-6-8-.6 5-6-8-.a 9-7-5-32 5---.257")),
    Song("Last Train Home", 120, 57, "IVCBRO", "reed", .09, 0.485,
         ("16451325",
          "3---2-35 6--3.12- 1---.346 5----... 3-58-3-- .2-3-75- 6---42-1 2----..."),
         ("43162541",
          ".6-8--a9 7---.5-7 8-5.3-2- 3------5 6-9---86 .7--5-32 1-6-5-4- 3-------"),
         ("36254125",
          ".3-57--- .6----3- 4-2-1--- 2---.... .4-68--- .5----3- 4-6-9-86 5-------")),
    Song("Satellite Dreams", 135, 63, "IVBCRO", "glass", 0, 0.575,
         ("66114455",
          "....3--- 8----.65 3------- ....5-2- 6-----8- a---9--- 7--5---- ........"),
         ("44661552",
          "a----8-6 5------- .3-6--8- 9---8--- c-----a- 9--7---- ....5--- 6-------"),
         ("22334411",
          "4------- ..6-8-9- 7------- ........ 8------- ..a-9-6- 5------- ....3---")),
    Song("Neon Coast", 115, 59, "IVCBVRO", "clav", .13, 0.537,
         ("26452635",
          ".42.6-.4 3--.1.35 .68-5-46 5--.2... .42.6-.8 8--.6.35 .75-3-57 5-2..53-"),
         ("41254536",
          "a-8.65-6 .5-3..35 6-4.68-9 .7-5..57 a-8.65-6 .7-5.29- 7-5.37-5 6--..3-5"),
         ("34342551",
          "3-5.7--- 6..15-4- 3-5.7--a 8---..68 9-6-4..6 7--.5.2- 5-7.9-7- 8---....")),
    Song("Circuit Breaker", 100, 61, "IVCBCRO", "pulse", 0, 0.431,
         ("61456245",
          "6.36-85. 3.13-52. 4.14-65. 2-5-735- 6.36-89. a.98-642 4658-64. 5-72-53-"),
         ("14564531",
          "8.58-9a- 8.68-5-4 7.57-9b- a-83-65- 8.68-9a- b.79-5-2 357a-97. 8---.531"),
         ("26342563",
          "2-4-6--- .3.6.8.9 7-5-3--- .1.4.6.8 9-6-4-2- 7-5-2-5- 6--38-63 5-3-257-")),
    Song("Blue Hour", 130, 58, "ICBVO", "flute", .04, 0.631,
         ("11446651",
          "3-----5- 2------- ..1-6--- 5----.3- 1------- ....3-6- 5------- ........"),
         ("22441165",
          "..6---8- 9------- a-----8- 6----.5- 3------- .2--3--5 6-----3- 2-------"),
         ("66332251",
          "8----.6- 3------- ..5-7--- 5------- 4-----6- 8--6---- 5------- ....2---")),
)


def degree(tonic, number):
    octave, step = divmod(number - 1, 7)
    return tonic + 12 * octave + (0, 2, 4, 5, 7, 9, 11)[step]


def harmony(key, root):
    # Invert the seventh chords into a compact middle register. Use a sixth
    # over V to leave the leading tone free for the melody.
    intervals = (0, 2, 4, 5 if root == 5 else 6)
    notes = [degree(key, root + i) for i in intervals]
    folded = [53 + (note - 53) % 12 for note in notes]
    # Keep the major seventh and tonic away from adjacent keys. Either open
    # the seventh below the chord or move the tonic above the other voices.
    if folded[0] - folded[3] == 1:
        if folded[0] < 60:
            folded[0] += 12
        else:
            folded[3] -= 12
    return sorted(folded)


def filter_audio(x, hz, mode="lowpass"):
    return signal.sosfilt(signal.butter(2, hz, mode, fs=RATE, output="sos"), x)


@lru_cache(maxsize=256)
def tone(voice, note, frames):
    # Lengths are in samples so repeated notes can reuse the same waveform.
    attack, release, decay = .009, .14, .42
    if voice in ("pad", "cloud"):
        attack, release, decay = (.22, .72, .14) if voice == "pad" else (.55, 1.6, .10)
    elif voice in ("glass", "tines", "chime"):
        release = .63
    elif voice in ("bass", "slap", "pulse", "clav", "pick"):
        attack, release = .004, .047
    elif voice == "flute":
        attack, release = .14, .68
    t = np.arange(frames + round(release * RATE)) / RATE
    p = TAU * 440 * 2 ** ((note - 69) / 12) * t
    vibrato = .11 * np.sin(TAU * t * 5.1) * np.minimum(1, 3 * t)
    sin, exp = np.sin, np.exp
    if voice in ("bass", "slap"):
        # Short pitch transient and a bright, rapidly closing filter.
        p += .36 * (1 - exp(-80*t))
        bite = .85 if voice == "slap" else .27
        x = sin(p) + .32 * sin(2*p) + bite * exp(-14*t) * (sin(3*p) + .4*sin(5*p))
        decay = 2.2 if voice == "slap" else .62
    elif voice in ("pad", "cloud", "haze"):
        # Three oscillators with independent slow drift.
        p += vibrato + .21 * sin(2.9*t + note)
        x = .59*sin(p) + .28*sin(p*1.005 + .55) + .22*sin(.996*p - .6)
        x += (.35 if voice == "haze" else .16)*sin(p*2) + .085*sin(p*3)
        if voice == "haze":
            x += .12*sin(4*p + .4) + .09*sin(5*p)
    elif voice in ("tines", "glass", "chime"):
        ratio = {"glass": 2.01, "tines": 3., "chime": 3.51}[voice]
        index = .7*exp(-5*t) + .23*exp(-1.2*t)
        x = sin(p + index*sin(ratio*p)) + .14*exp(-3*t)*sin(2.003*p)
        decay = {"glass": .92, "tines": 1.48, "chime": 3.65}[voice]
    elif voice == "reed":
        x = sin(p + vibrato + (.48 + .78*exp(-7*t))*sin(p*2))
        x += .21*sin(2.004*p + vibrato)
    elif voice == "flute":
        x = sin(p + vibrato) + .09*sin(2*p) + .14*sin(3*p + vibrato)
        x *= .88 + .1*sin(4.4*t)
    elif voice == "brass":
        p += vibrato + .43*exp(-28*t)
        x = sin(p + (.34 + .58*exp(-6*t))*sin(p)) + .19*sin(2.005*p)
    elif voice == "pulse":
        # Band-limited pulse. A little vibrato on held notes.
        p += vibrato
        x = sum(sin(k*p)*np.sin(.36*np.pi*k)/k for k in range(1, 10))
    elif voice in ("pick", "clav"):
        x = sin(p + .95*exp(-11*t)*sin(2*p)) + .3*exp(-5*t)*sin(2*p)
        decay = 8 if voice == "pick" else 3.6
    else:
        raise ValueError(voice)
    envelope = np.minimum(1, t/attack) * exp(-decay*t)
    tail = np.maximum(0, (t - frames/RATE)/release)
    return x * envelope * (1 - tail)**2


def drum_kit(rng):
    t = np.arange(RATE) / RATE
    noise = rng.standard_normal(len(t))
    kick = np.sin(TAU*(50*t + 3*(1 - np.exp(-38*t)))) * np.exp(-11*t)
    snare = .6*np.sin(TAU*(178*t + .63*(1 - np.exp(-47*t)))) * np.exp(-24*t)
    snap = filter_audio(filter_audio(noise, 1050, "highpass"), 6500)
    snare += .44*snap*np.exp(-15*t)
    rim = (np.sin(TAU*484*t) + .5*np.sin(TAU*727*t) + snap*.33)*np.exp(-61*t)
    metal = filter_audio(noise, 6200, "highpass")
    kit = dict(kick=kick, snare=snare, rim=rim, hat=metal*np.exp(-63*t),
               open=metal*np.exp(-15*t), wash=metal*np.exp(-4*t))
    return {name: x * np.minimum(t*700, 1) * np.minimum((1-t)*15, 1) for name, x in kit.items()}


# Kick and snare positions and two alternating bass lines on a sixteenth
# grid. r = root, o = octave, f = fifth, n = step toward the next root.
GROOVES = {
    "haze":  ((0, 4, 8, 12), (4, 12), "r-r-o-r-r-f-o-r-", "r-r-o-r-r-f-o-n-"),
    "tines": ((0, 7, 10), (4, 12),    "r-----..f--.o--.", "r--...o-r---..n-"),
    "brass": ((0, 4, 8, 12), (4, 12), "r-.o..r-r-.o..f-", "r-o-..r-r-f.o.n-"),
    "reed":  ((0, 6, 11), (4, 12),    "r-----f-o--.r--.", "r--..rf-r---..n-"),
    "glass": ((0, 10), (8,),          "r---------------", "r---------f-----"),
    "clav":  ((0, 3, 6, 10), (4, 12), "r-.o..r-.of.r..o", "r-.o.r..f-o.r.n."),
    "pulse": ((0, 6, 8, 14), (4, 12), "r-o-r-f-r-o-r-f-", "r-ro..f-r-o.frn-"),
    "flute": ((0,), (),               "r---------------", "r---------------"),
}

# Arpeggios play chord tones by pitch, starting at index 0. Sparse
# offbeats leave room for the live-sounding keys to comp on the swung cuts.
FIGURES = {
    "haze":  "02132013", "tines": "...2..1.", "brass": ".1.3.2.3", "reed": "0.21.3.2",
    "glass": "0..2..13", "clav": ".2..1..3", "pulse": "01232132", "flute": "..0..2..",
}


def events(line):
    for i, token in enumerate(line):
        if token not in ".-":
            end = i + 1
            while end < len(line) and line[end] == "-":
                end += 1
            yield i, token, end - i


def place(track, start, sound, gain):
    at = max(0, round(start * RATE))
    count = min(len(sound), len(track) - at)
    if count > 0:
        track[at:at + count] += gain * sound[:count]


def arrange(song, rng, frames):
    lead, bed, low, drums = np.zeros((4, frames))
    beat = song.seconds / (32 * len(song.form))
    style = song.voice
    quiet = style in ("glass", "flute")
    syncopated = style in ("tines", "clav")
    kit = drum_kit(rng)
    kicks, snares, *lines = GROOVES[style]
    sections = {"I": song.verse, "V": song.verse, "O": song.verse,
                "C": song.chorus, "R": song.chorus, "B": song.bridge}

    def onset(step):
        return start + (step + (step % 2)*song.swing)*beat/4

    def play(bus, step, voice, note, length, velocity):
        offset = rng.uniform(-.006, .006) if song.swing else 0
        sound = tone(voice, note, round(beat * length * RATE))
        place(bus, onset(step) + offset, sound, velocity*rng.uniform(.94, 1.04))

    for part, section in enumerate(song.form):
        chords, melody = sections[section]
        for bar, (root, phrase) in enumerate(zip(map(int, chords), melody.split(), strict=True)):
            start = (8*part + bar)*4*beat
            final = part == len(song.form) - 1
            # Land on the tonic on the penultimate downbeat and let it ring.
            if final and bar == 6:
                for i, step in enumerate((1, 5, 8, 10, 12)):
                    play(bed, i*.23, "cloud", degree(song.key, step) - 12, 4.6, .122)
                play(low, 0, "bass", song.key-24, 3.6, .29)
                play(lead, 0, style, song.key+12, 3.8, .17)
                play(lead, 3, "glass", song.key+19, 3.6, .093)
                play(lead, 6, "glass", song.key+24, 3.4, .063)
                break

            full = section in "CR"
            thin = section == "B" and bar < 4 or section == "I" and bar < 4
            coda = final and bar >= 4
            notes = harmony(song.key, root)
            bass = 32 + (degree(song.key, root)-32) % 12
            next_chords = sections[song.form[part+1]][0] if not final else "1"
            following = int(chords[bar + 1] if bar < 7 else next_chords[0])
            target = 32 + (degree(song.key, following)-32) % 12
            pickup = target + (1 if target < bass else -1)

            # Chord voicings, passing bass notes and rhythm keys.
            for i, note in enumerate(notes):
                play(bed, .08*i, "cloud" if quiet else "pad", note, 3.8,
                     .116 if quiet else .062 if syncopated else .089)
                if syncopated or style == "reed":
                    accents = ((0, 1.6), (7, .8), (12, .65)) if style != "clav" else (
                        (2, .27), (5, .16), (9, .26), (14, .24))
                    for at, duration in accents:
                        if not thin or at < 5:
                            play(bed, at + .05*i, "clav" if style == "clav" else "tines",
                                 note, duration, .108 if at < 5 else .076)
            if thin or coda:
                play(low, 0, "bass", bass, 3.65, .18)
            else:
                pitches = {"r": bass, "o": bass+12, "f": bass+7, "n": pickup}
                for at, token, length in events(lines[bar % 2]):
                    play(low, at, "slap" if style == "clav" else "bass",
                         pitches[token], .22*length, .34 if token == "r" else .265)

            # Hand the melody to the electric piano during the
            # breakdown. The returning high refrain has parallel thirds.
            if section == "I" and bar == 3:
                play(lead, 10, "glass", notes[1] + 12, .48, .093)
                play(lead, 12, "glass", notes[2] + 12, .92, .13)
            if section != "I" or bar >= 4:
                for at, digit, length in events(phrase):
                    step = int(digit, 13)
                    voice = "tines" if section in "BO" and not quiet else style
                    gain = .25 if full else .218
                    play(lead, 2*at, voice, degree(song.key, step),
                         .46*length, gain if not coda else .155)
                    if section == "R" and length >= 2 and step >= 5:
                        play(lead, 2*at+.08, "flute", degree(song.key, step-2),
                             .44*length, .093)

            figure = FIGURES[style]
            if bar % 2:
                figure = figure[::-1]
            for at, token, _ in events(figure):
                if coda or thin and at % 2:
                    continue
                voice = "pick" if style in ("brass", "pulse", "clav") else "chime"
                play(bed, at*2, voice, notes[int(token)] + 12,
                     .39 if voice == "pick" else .82, .091 if thin or full else .069)

            if thin or coda or style == "flute":
                continue
            if bar == 0 and full:
                place(drums, start, kit["wash"], .077)
            scale = .58 if quiet else .76 if section in "IOB" else 1
            for step in kicks:
                place(drums, onset(step), kit["kick"], .50*scale)
            for step in snares:
                drum = "rim" if style in ("tines", "glass") else "snare"
                place(drums, onset(step)+.009, kit[drum], .305*scale)
            for step in range(0, 16, 4 if quiet else 2):
                accent = step % 4 == 2
                sound = "open" if accent and full and step in (6, 14) else "hat"
                place(drums, onset(step)+rng.uniform(-.006, .006), kit[sound],
                      (.094 if accent else .053)*scale*rng.uniform(.82, 1.1))
            if bar in (3, 7) and not quiet:
                for step, gain in ((11, .078), (14, .126), (15, .082)):
                    place(drums, onset(step), kit["snare"], gain)
            elif syncopated:
                place(drums, onset(9), kit["rim"], .061)
    return lead, bed, low, drums


def mix(song):
    # Use whole ADPCM words (four samples) so RIFF never needs a pad byte.
    frames = round(song.seconds * RATE / 4) * 4
    rng = np.random.default_rng(0x4B5549 + SONGS.index(song))
    beat = song.seconds / (32 * len(song.form))
    lead, bed, low, drums = arrange(song, rng, frames)
    # Dotted-eighth repeats and a diffuse, damped room response in mono.
    quiet = song.voice in ("glass", "flute")
    echoes = filter_audio(lead, 3100)
    for tap in range(1, 4):
        place(lead, tap*.75*beat, echoes, (.36 if quiet else .26)**tap)
    seconds = 3.8 if quiet else 1.7
    t = np.arange(round(seconds*RATE))/RATE
    room = rng.standard_normal(len(t))*np.exp(-6*t/seconds)*np.minimum(1, t*18)
    room /= np.sqrt((room**2).sum())
    send = filter_audio(lead + .7*bed + .31*drums, 240, "highpass")
    wet = signal.oaconvolve(send, filter_audio(room, 3900))[:frames]
    music = lead + bed + (.48 if quiet else .29)*wet
    if song.voice == "tines":
        # Rain on a window: band-limited hiss under the keys with a slow
        # gust envelope and occasional, very quiet pitched drops.
        rain = filter_audio(filter_audio(rng.standard_normal(frames), 680, "highpass"), 4800)
        music += rain * np.interp(np.arange(frames), np.linspace(0, frames, 80),
                                  rng.uniform(.008, .024, 80))
        for start in rng.uniform(0, song.seconds, 405):
            drop = tone("pick", int(rng.integers(87, 100)), 490)
            place(music, start, drop, rng.uniform(.002, .013))
    x = filter_audio(music + low + drums, 29, "highpass")
    x = filter_audio(x, 4900 if song.voice == "tines" else 9000)
    x = .78*np.tanh(1.31*x)
    for end, seconds in ((x, .9), (x[::-1], 2.2)):
        size = round(RATE*seconds)
        end[:size] *= .5 - .5*np.cos(np.linspace(0, np.pi, size))
    x *= song.gain
    if np.max(np.abs(x)) >= 1:
        raise ValueError(f"Clipping in {song.title}")
    return np.rint(x * 32767).astype("<i2").tobytes()


def render(song, directory, adpcm):
    pcm = directory / (song.slug + ".wav")
    with wave.open(str(pcm), "wb") as output:
        output.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
        output.writeframes(mix(song))
    print(f"{pcm}: {song.title}, {song.seconds}s")
    if adpcm:
        encode_adpcm(pcm, directory / (song.slug + "-aica.wav"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--directory", type=Path, default=ROOT / "build/menu-audio")
    parser.add_argument("--adpcm", action="store_true", help="also encode the bundled Yamaha files")
    parser.add_argument("--track", choices=[s.slug for s in SONGS], help="render a single piece")
    args = parser.parse_args()
    args.directory.mkdir(parents=True, exist_ok=True)
    for song in SONGS:
        if args.track in (None, song.slug):
            render(song, args.directory, args.adpcm)


if __name__ == "__main__":
    main()
