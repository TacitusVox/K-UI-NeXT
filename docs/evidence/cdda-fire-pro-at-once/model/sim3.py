#!/usr/bin/env python3
"""Model of the CD music's card stream and output ring (Test 100's reader), for the dry-ring study.

Time in microseconds. One wire byte is 0.64 us (12.5 Mbit/s). A card block is 516 wire bytes
(idle, token, 512 data, 2 CRC). The stream receives runs of at most 8192 bytes into a 32768-byte
ring, and begins a run only with 8192 bytes of room; every run end loses one byte; a bus hold (a
read of the sound chip) during a run loses one byte and stops the receiver until it is served.
A block with one lost data byte is rebuilt; with two, or a lost CRC byte, it is read again: the
stream is given up, the next heartbeat's visit leaves the card seeking, the one after reads the
block by programmed transfers and begins a new stream.

The output keeps up to 9871 frames ahead of the sound chip, takes at most 2048 frames a
heartbeat (60 a second), and begins its ring again when less than 241 frames are ahead.

The game is an assumed load: commands, each a masked section with one read of the sound chip,
in trains (--model poisson: trains at random times; --model frame: trains at a time behind the
heartbeat, alone or as a burst). An interrupt of the stream's that the game's code lets in is
served --serve-us later and the game goes on --isr-us later.

Rules (--rule):
  now   : Test 100. A cut behind a run of 128 bytes and more is received on at once; a shorter
          run waits 82 us doubling to 1.31 ms (timer).
  hold  : after a cut inside a run the stream stands until the next heartbeat's card visit.
  wait  : after any cut inside a run the stream waits --wait-us by the timer (the proposal:
          2621.44, 2048 ticks).
  both  : wait, and a heartbeat's card visit ends the wait early.
"""
import argparse, bisect, random, sys

BYTE = 0.64
BLOCK = 516
RING = 32768
SEG = 8192
GOOD = 128
TICK = 1.28
BACK_MIN, BACK_MAX = 64 * TICK, 1024 * TICK
HB = 1e6 / 60.0
FRAME_US = 1e6 / 44100.0
MOST = (12224 - 2048) - 241 - 64      # 9871 frames
MARGIN = 241
PRIME = 4410
FILL = 2048
RINGF = 12224

class Stream:
    def __init__(s, sim):
        s.sim = sim; s.state = 'OFF'
    def start(s, now):
        s.head = 0; s.floor = 0; s.holes = []; s.backoff = BACK_MIN
        s.pending = None; s.state = 'RUN'
        s.seg_begin = s.run_begin = 0; s.seg_len = SEG; s.t0 = now
        s.sim.n['starts'] += 1
    def stop(s):
        s.state = 'OFF'; s.pending = None
    # how far the bytes have landed at time `now`
    def landed(s, now):
        if s.state != 'RUN': return s.head
        if s.pending: return s.pending[1]
        got = int((now - s.t0) / BYTE)
        return s.seg_begin + min(max(got, 0), s.seg_len)
    def count_end_time(s):
        return s.t0 + (s.seg_len + 2) * BYTE
    # the receiver stops: by a bus hold at `now` (cut) or by its count
    def note_stop(s, now):
        """Register a count end that has happened by `now` (unserved)."""
        if s.state == 'RUN' and not s.pending and now >= s.count_end_time():
            s.pending = ('count', s.seg_begin + s.seg_len, s.count_end_time())
    def bus_hold(s, now):
        """A G2 read at `now`: an overrun if the receiver is receiving."""
        if s.state != 'RUN' or s.pending: return False
        s.note_stop(now)
        if s.pending: return False
        got = int((now - s.t0) / BYTE)
        if got < 0: return False
        s.pending = ('cut', s.seg_begin + min(got, s.seg_len), now)
        return True
    def serve(s, now, visit):
        """kui_wire_service at `now`. visit: 'tick' (heartbeat's card visit) or 'deliver'."""
        n = s.sim.n; rule = s.sim.a.rule
        if s.state == 'RUN':
            s.note_stop(now)
            if not s.pending: return
            kind, at, _ = s.pending; s.pending = None
            lost = at + 1                     # the receiver held byte `at`; the next is lost
            s.holes.append(lost); s.head = lost + 1
            run = s.head - 1 - s.run_begin
            cut = kind == 'cut'
            n['cuts' if cut else 'segments'] += 1
            if not cut:
                if run >= GOOD: s.backoff = BACK_MIN
                s.arm(now); return
            if rule == 'hold':
                s.state = 'HELD'; n['holds'] += 1
                return
            if rule in ('wait', 'both'):
                s.state = 'WAIT'; s.t_resume = now + s.sim.a.wait_us; n['waits'] += 1
                return
            if run >= GOOD:
                s.backoff = BACK_MIN; s.arm(now); return
            s.state = 'WAIT'; s.t_resume = now + s.backoff; n['waits'] += 1
            if s.backoff < BACK_MAX: s.backoff *= 2
        elif s.state == 'WAIT':
            if now >= s.t_resume or (rule == 'both' and visit == 'tick'): s.arm(now)
        elif s.state == 'FULL':
            s.arm(now)
        elif s.state == 'HELD':
            if visit == 'tick': s.arm(now)
    def arm(s, now):
        used = s.head - s.floor
        room = RING - 2 - used if used + 2 < RING else 0
        if room < SEG:
            if s.state != 'FULL': s.sim.n['fulls'] += 1
            s.state = 'FULL'; return
        a = s.sim.a
        limit = SEG
        if getattr(a, 'quiet_to', 0.0) > getattr(a, 'quiet_from', 0.0):
            # quiet time: no run inside [quiet_from, quiet_to) behind each heartbeat, and none that reaches it
            ph = now % HB
            if a.quiet_from <= ph < a.quiet_to:
                s.state = 'WAIT'; s.t_resume = now - ph + a.quiet_to; s.sim.n['quiet'] = s.sim.n.get('quiet', 0) + 1
                return
            dt = (a.quiet_from - ph) % HB
            limit = int(dt / BYTE) - 8
            if limit < BLOCK:
                s.state = 'WAIT'; s.t_resume = now + dt + (a.quiet_to - a.quiet_from); s.sim.n['quiet'] = s.sim.n.get('quiet', 0) + 1
                return
        s.seg_begin = s.run_begin = s.head
        s.seg_len = min(SEG, limit, RING - (s.head % RING))
        s.t0 = now + s.sim.a.arm_us
        s.state = 'RUN'; s.pending = None
    def next_block(s, now):
        """Parse the next block if it has landed: 'need', 'clean', 'rebuilt' or 'loose'."""
        first = s.floor
        if s.landed(now) < first + BLOCK: return 'need'
        i = bisect.bisect_left(s.holes, first)
        data = crc = 0
        while i < len(s.holes) and s.holes[i] < first + BLOCK:
            off = s.holes[i] - first
            if 2 <= off < 514: data += 1
            elif off >= 514: crc += 1
            i += 1
        kind = 'clean' if not data and not crc else 'rebuilt' if data == 1 and not crc else 'mended' if data + crc <= getattr(s.sim.a,'mend',0) else 'loose'
        if kind == 'mended': s.sim.n['mended'] = s.sim.n.get('mended', 0) + 1
        if kind != 'loose':
            s.floor = first + BLOCK
            if len(s.holes) > 64: s.holes = s.holes[bisect.bisect_left(s.holes, s.floor):]
        return kind

class Sim:
    def __init__(s, a):
        s.a = a; s.rng = random.Random(a.seed)
        s.n = dict.fromkeys(('starts cuts segments waits fulls holds blocks rebuilt loose seek_waits pio dry hb '
                             'visits dead_hb chipcuts events commands').split(), 0)
        s.w = Stream(s)
        s.card = 'SEEK0'          # SEEK0: nothing sent; SEEK1: token waited for; STREAM
        s.phase = 'OFF'; s.written = 0; s.played_at = None; s.music_us = 0.0; s.silent_us = 0.0
        s.masked_until = 0.0
        s.dry_times = []
        s.queue = []
    # ---- game events: G2 reads by the game, in masked sections ----
    def gen_events(s, t_from, t_to):
        """Game commands (start times) in [t_from, t_to): trains and singles."""
        a = s.a; out = []
        if a.model == 'poisson':
            t = t_from
            lam = a.rate / 1e6
            while lam > 0:
                t += s.rng.expovariate(lam)
                if t >= t_to: break
                n = 1 if s.rng.random() < a.single else max(2, int(s.rng.expovariate(1.0 / a.mean_n)) + 2)
                out.append((t, n))
        elif a.model == 'frame2':
            # Heisei-like: every heartbeat (game frame) with probability a.busy, a train of exactly a.fixed_n
            # reads a.cmd_us apart at a.phase_us (+ up to a.jitter_us) behind the heartbeat; with probability
            # a.extra_p it runs on for a.extra_n more reads (a sound start's slot search). Singles at a.rate.
            k = int(round(t_to / HB)) - 1
            base = k * HB
            if k % a.frames == 0 and s.rng.random() < a.busy:
                n = a.fixed_n + (a.extra_n if s.rng.random() < a.extra_p else 0)
                tt = base + a.phase_us + s.rng.uniform(0, a.jitter_us)
                s.queue.append((tt, n))
            out.extend((max(t, t_from), n) for (t, n) in s.queue if t < t_to)
            s.queue = [(t, n) for (t, n) in s.queue if t >= t_to]
            lam = a.rate / 1e6
            t = t_from
            while lam > 0:
                t += s.rng.expovariate(lam)
                if t >= t_to: break
                out.append((t, 1))
            out.sort()
        elif a.model == 'frame':
            # a burst of trains a game frame (every a.frames-th heartbeat) with probability a.busy, at a
            # phase behind the heartbeat's start (a.phase_us and up to a.jitter_us more); a train that
            # falls into a heartbeat's own masked work comes at its end, one behind the next heartbeat
            # is kept for it. Singles at a.rate a second besides.
            k = int(round(t_to / HB)) - 1          # the heartbeat this stretch follows
            base = k * HB
            if k % a.frames == 0 and s.rng.random() < a.busy:
                tt = base + a.phase_us + s.rng.uniform(0, a.jitter_us)
                for j in range(a.burst):
                    n = max(2, int(s.rng.expovariate(1.0 / a.mean_n)) + 2)
                    s.queue.append((tt + j * a.gap_us, n))
            out.extend((max(t, t_from), n) for (t, n) in s.queue if t < t_to)
            s.queue = [(t, n) for (t, n) in s.queue if t >= t_to]
            lam = a.rate / 1e6
            t = t_from
            while lam > 0:
                t += s.rng.expovariate(lam)
                if t >= t_to: break
                out.append((t, 1))
            out.sort()
        return out
    # ---- the game runs from t0 to t1 (interrupts open between its masked sections) ----
    def game(s, t0, t1, trains):
        """The game's commands, and the stream's interrupts between them. An interrupt of the stream's
        (a run's end, a cut, a wait's timer) is answered when interrupts are open: the stream is served
        a.serve_us later, and the game goes on a.isr_us later, so the rest of a train comes later too."""
        a = s.a; w = s.w
        cmds = []
        for (t, n) in trains:
            s.n['events'] += 1
            if a.model == 'frame2' and t < t0: t = t0   # the game was held by the heartbeat: its train comes after, whole
            for i in range(n): cmds.append(t + i * a.cmd_us)
        cmds.sort()
        t = t0; shift = 0.0; i = 0
        while True:
            c = max(cmds[i] + shift, t) if i < len(cmds) else None
            target = t1 if c is None or c >= t1 else c
            # the stream's next interrupt, if it comes before the game's next masked section
            te = None
            if w.state == 'RUN': te = t if w.pending else w.count_end_time()
            elif w.state == 'WAIT': te = w.t_resume
            if te is not None and te <= target:
                t = max(t, te)
                w.serve(t + a.serve_us, 'deliver')
                t += a.isr_us; shift += a.isr_us
                continue
            if target >= t1: break      # the rest of a train behind the heartbeat is dropped (rare)
            s.n['commands'] += 1
            w.note_stop(c + a.read_us)
            w.bus_hold(c + a.read_us)
            t = c + a.mask_us           # the command's masked section ends: a pending stop is answered next
            i += 1
    # ---- one heartbeat at T: returns its end ----
    def heartbeat(s, T):
        a = s.a; w = s.w; n = s.n
        n['hb'] += 1
        now = T + a.chip_us
        # the output's own reads of the chip, ahead of its card visits (Rule F1)
        if s.phase != 'OFF' or True:
            if w.bus_hold(now): n['chipcuts'] += 1
        now += a.out_us
        want = 0
        newseg = False
        if s.phase == 'RUN':
            played = int((T - s.key_t) / FRAME_US)
            ahead = s.written - played
            if ahead < MARGIN:
                n['dry'] += 1; s.dry_times.append(T)
                s.phase = 'OFF'; s.dry_t = T
                return now
            want = min(MOST - ahead, FILL) if ahead < MOST else 0
        elif s.phase == 'OFF':
            s.phase = 'PRIME'; s.written = 0; newseg = True
            want = FILL
        elif s.phase == 'PRIME':
            if s.written >= PRIME:
                s.phase = 'RUN'; s.key_t = T
                if hasattr(s, 'dry_t'): s.silent_us += T - s.dry_t
                return now
            want = min(RINGF - 128 - s.written, FILL)
        if newseg:
            # the play is taken up where the drive stands: the stream ends, the card seeks
            w.stop(); s.card = 'SEEK0'; s.klist = []
        room_blocks = (want * 4) // 512
        if room_blocks <= 0: return now
        elapsed = 0.0; got_hb = 0; seek_ok = True; rounds = 0
        while room_blocks > 0:
            rounds += 1
            t_v = now
            got = 0
            again = False
            now += a.visit_us
            if s.card == 'KEPT':
                while got < min(2, room_blocks) and s.klist and s.klist[0] != 'loose':
                    s.klist.pop(0); got += 1; n['blocks'] += 1; now += a.block_us
                if got == 0:
                    if s.klist: s.klist.pop(0); n['loose'] += 1; s.kbad = True
                    else: s.kbad = False
                    s.card = 'SEEK0'
            elif s.card != 'STREAM':
                if not seek_ok: break
                seek_ok = False
                if s.card == 'SEEK0':
                    s.card = 'SEEK1'; n['seek_waits'] += 1
                    now += a.slice_us
                    if not getattr(a, 'fast', 0): break
                    now += a.fast
                if s.card == 'SEEK1':
                    now += a.pio_us; n['pio'] += 1
                    got += 1
                    for _ in range(getattr(a, 'more', 0)):
                        if got < room_blocks and elapsed + (now - t_v) + a.pio_us < 3000.0: got += 1; now += 1000.0; n['pio'] += 1
                    if getattr(a, 'keepmode', '') == 'k1' and getattr(s, 'klist', None): s.card = 'KEPT'
                    else: w.start(now); s.card = 'STREAM'
            if s.card == 'STREAM':
                while True:
                    w.serve(now, 'tick')
                    if got >= min(2, room_blocks): break
                    k = w.next_block(now)
                    if k == 'need': break
                    if k == 'loose':
                        n['loose'] += 1
                        s.klist = []
                        if getattr(a, 'keepmode', ''):
                            while True:
                                w.floor += BLOCK
                                k2 = w.next_block(now)
                                if k2 == 'need': break
                                s.klist.append(k2)
                                if k2 != 'loose': w.floor -= BLOCK
                            n['kept'] = n.get('kept', 0) + len(s.klist)
                        w.stop(); s.card = 'SEEK0'
                        again = bool(getattr(a,'same',0)) and seek_ok and elapsed + now - t_v < a.same
                        break
                    got += 1; n['blocks'] += 1
                    if k == 'rebuilt': n['rebuilt'] += 1
                    now += a.block_us
            n['visits'] += 1
            elapsed += now - t_v
            n['maxhb'] = max(n.get('maxhb',0), elapsed)
            if again:
                s.written += 128 * got; room_blocks -= got; got_hb += got
                continue
            if not got: break
            s.written += 128 * got; room_blocks -= got; got_hb += got
            if s.card not in ('STREAM','KEPT') or elapsed + a.longest_us > 3000.0: break
        if not got_hb: n['dead_hb'] += 1
        return now
    def run(s):
        a = s.a
        t = 0.0; end = a.seconds * 1e6
        k = 0
        while t < end:
            T = k * HB; k += 1
            # the game from the last heartbeat's end to this one
            trains = s.gen_events(max(t, 0.0), T) if T > t else []
            s.game(t, T, trains)
            t = s.heartbeat(T)
        return s.report(end)
    def report(s, end):
        n = s.n; sec = end / 1e6
        music = sec - s.silent_us / 1e6
        r = dict(n)
        r.update(sec=sec, music=music, cuts_s=n['cuts'] / music, fulls_s=n['fulls'] / music, loose_s=n['loose'] / music,
                 rebuilt_pct=100.0 * n['rebuilt'] / max(1, n['blocks']), dry_min=60.0 * n['dry'] / music,
                 silent_each=(s.silent_us / 1e3 / n['dry']) if n['dry'] else 0.0, visits_hb=n['visits'] / n['hb'],
                 dead_pct=100.0 * n['dead_hb'] / n['hb'], blocks_hb=n['blocks'] / n['hb'],
                 cuts_per_loose=n['cuts'] / max(1, n['loose']), events_s=n['events'] / sec)
        return r

def main():
    p = argparse.ArgumentParser()
    p.add_argument('--rule', default='now', choices=['now', 'hold', 'wait', 'both'])
    p.add_argument('--wait-us', type=float, default=2621.0)
    p.add_argument('--model', default='poisson', choices=['poisson', 'frame', 'frame2'])
    p.add_argument('--rate', type=float, default=55.0, help='events a second (poisson), or singles a second (frame)')
    p.add_argument('--single', type=float, default=0.05, help='share of events that are one command (poisson)')
    p.add_argument('--mean-n', type=float, default=8.0, help='mean commands of a train beyond two')
    p.add_argument('--cmd-us', type=float, default=30.0)
    p.add_argument('--mask-us', type=float, default=15.0)
    p.add_argument('--read-us', type=float, default=3.0)
    p.add_argument('--serve-us', type=float, default=30.0, help='from interrupts open to the stream served')
    p.add_argument('--isr-us', type=float, default=50.0, help='from interrupts open to the game going on')
    p.add_argument('--arm-us', type=float, default=5.0)
    p.add_argument('--chip-us', type=float, default=20.0)
    p.add_argument('--out-us', type=float, default=120.0)
    p.add_argument('--visit-us', type=float, default=20.0)
    p.add_argument('--block-us', type=float, default=170.0)
    p.add_argument('--longest-us', type=float, default=520.0)
    p.add_argument('--slice-us', type=float, default=60.0)
    p.add_argument('--pio-us', type=float, default=1220.0)
    p.add_argument('--frames', type=int, default=1)
    p.add_argument('--busy', type=float, default=1.0)
    p.add_argument('--phase-us', type=float, default=3000.0)
    p.add_argument('--jitter-us', type=float, default=0.0)
    p.add_argument('--burst', type=int, default=1, help='trains a game frame (frame model)')
    p.add_argument('--gap-us', type=float, default=0.0, help='from one train of a burst to the next')
    p.add_argument('--fixed-n', type=int, default=256)
    p.add_argument('--extra-p', type=float, default=0.0)
    p.add_argument('--extra-n', type=int, default=0)
    p.add_argument('--seconds', type=float, default=600.0)
    p.add_argument('--seed', type=int, default=1)
    a = p.parse_args()
    r = Sim(a).run()
    keys = 'music cuts_s fulls_s loose_s rebuilt_pct dry_min silent_each visits_hb dead_pct blocks_hb cuts_per_loose events_s chipcuts starts'.split()
    print(' '.join('%s=%s' % (k, ('%.2f' % r[k]) if isinstance(r[k], float) else r[k]) for k in keys))

if __name__ == '__main__':
    main()
