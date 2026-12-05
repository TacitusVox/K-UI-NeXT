#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 104 (WHOSE): the stream's model with the rule and without it, over the
same courses, in which no title touches a timer.

usage: test_toy_wire_whose_writes.py writes-before.txt writes-whose.txt [stdout-before.txt stdout-whose.txt]

The two write logs come from tests/test_toy_wire_stream.c run with
KUI_WIRE_WRITE_LOG: every write to the timer start register, to a spare
timer's reload, count and control, to the priority register and to the
title's table, each with the part of a stream's life it came in (B its
beginning, E its end, R between them), and each course's counters word for
word.

What must hold, course by course:

- the counters are equal, word for word;
- the writes to the priority register and to the table are equal, in their
  order and their parts;
- every arming of a timer is equal: stopped, reload all ones, the wait's
  length, control 0x0022, started;
- where the build without the rule stops the timer and writes control 0x0002
  at a stream's beginning, the build with the rule writes nothing;
- where the build without the rule ends a wait (stop, control 0x0002), the
  build with the rule puts the timer back: stop, then the control, the reload
  and the count as found;
- where the build without the rule ends a stream (stop, control 0x0002, then
  reload, count and control as found), the build with the rule writes the
  put-back if a wait stood armed and nothing of the timer otherwise.

"As found" is what the build without the rule writes back at a stream's end.
This compares two models on the computer, not the console.
"""
import sys

TSTR = 0xffd80004
TMU = (0xffd80014, 0xffd8002c)


def reg(address):
    return (address - 0xffd80008) // 12, (address - 0xffd80008) % 12


def is_tmu(address):
    return TMU[0] <= address < TMU[1]


def courses(path):
    """The log as a list of (counters line, writes) per course."""
    out, writes = [], []
    with open(path) as handle:
        for line in handle:
            if line.startswith('course '):
                out.append((line.strip(), writes))
                writes = []
            else:
                phase, address, value = line.split()
                writes.append((phase, int(address, 16), int(value, 16)))
    if writes:
        raise AssertionError('%s: writes behind the last course' % path)
    return out


def tokens(writes, where):
    out, i = [], 0
    while i < len(writes):
        phase, address, value = writes[i]
        if address == TSTR:
            if i + 1 >= len(writes) or not is_tmu(writes[i + 1][1]):
                raise AssertionError('%s: a write to the start register with no timer register behind it' % where)
            k, field = reg(writes[i + 1][1])
            if value & (1 << k):
                raise AssertionError('%s: a group that does not begin by stopping its timer' % where)
            if field == 0:
                group = writes[i:i + 5]
                base = 0xffd80008 + 12 * k
                if ([g[1] for g in group] != [TSTR, base, base + 4, base + 8, TSTR] or
                        any(g[0] != 'R' for g in group) or group[1][2] != 0xffffffff or group[3][2] != 0x0022 or
                        group[4][2] != (value | 1 << k)):
                    raise AssertionError('%s: an arming that is not stop, reload, count, control, start' % where)
                out.append(('arm', k, group[2][2]))
                i += 5
            elif field == 8:
                j, rest = i + 2, []
                while j < len(writes) and is_tmu(writes[j][1]) and reg(writes[j][1])[0] == k and writes[j][0] == phase:
                    rest.append((reg(writes[j][1])[1], writes[j][2]))
                    j += 1
                out.append(('stop', phase, k, writes[i + 1][2], tuple(rest)))
                i = j
            else:
                raise AssertionError('%s: a stop followed by a write of the count' % where)
        elif is_tmu(address):
            raise AssertionError('%s: a timer register written outside a group: %08x' % (where, address))
        else:
            out.append(('w', phase, address, value))
            i += 1
    return out


def main():
    before, whose = courses(sys.argv[1]), courses(sys.argv[2])
    if len(before) != len(whose) or not before:
        raise AssertionError('%d courses without the rule, %d with it' % (len(before), len(whose)))
    count = dict(arm=0, start=0, wait=0, idle_end=0, armed_end=0, other=0)
    for number, ((line_b, writes_b), (line_w, writes_w)) in enumerate(zip(before, whose)):
        where = 'course %d' % number
        if line_b != line_w:
            raise AssertionError('%s: the counters differ:\n%s\n%s' % (where, line_b, line_w))
        tb, tw = tokens(writes_b, where + ' without the rule'), tokens(writes_w, where + ' with the rule')
        found = {}
        for token in tb:
            if token[0] == 'stop' and token[1] == 'E':
                k, rest = token[2], token[4]
                if token[3] != 0x0002 or [r[0] for r in rest] != [0, 4, 8]:
                    raise AssertionError('%s: a stream end without the rule that is not stop, 0x0002, reload, count, control' % where)
                values = (rest[0][1], rest[1][1], rest[2][1])
                if found.setdefault(k, values) != values:
                    raise AssertionError('%s: timer %d put back with other values at another end' % (where, k))
        armed, j = {}, 0

        def take(expected, what):
            nonlocal j
            if j >= len(tw) or tw[j] != expected:
                raise AssertionError('%s: %s: with the rule %r, expected %r' %
                                     (where, what, tw[j] if j < len(tw) else None, expected))
            j += 1

        for token in tb:
            if token[0] == 'w':
                take(token, 'a write to the priorities or the table')
                count['other'] += 1
            elif token[0] == 'arm':
                take(token, 'an arming')
                armed[token[1]] = True
                count['arm'] += 1
            else:
                _, phase, k, control, rest = token
                if k not in found:
                    raise AssertionError('%s: timer %d is never put back without the rule' % (where, k))
                f = found[k]
                back = ('stop', phase, k, f[2], ((0, f[0]), (4, f[1])))
                if phase == 'B':
                    if control != 0x0002 or rest:
                        raise AssertionError('%s: a stream start without the rule that is not stop, 0x0002' % where)
                    count['start'] += 1
                elif phase == 'R':
                    if control != 0x0002 or rest or not armed.get(k):
                        raise AssertionError('%s: a wait end without the rule that is not stop, 0x0002 under an armed wait' % where)
                    take(back, "a wait's end")
                    armed[k] = False
                    count['wait'] += 1
                elif armed.get(k):
                    take(back, "a stream's end under an armed wait")
                    armed[k] = False
                    count['armed_end'] += 1
                else:
                    count['idle_end'] += 1
        if j != len(tw):
            raise AssertionError('%s: with the rule %d more writes: %r' % (where, len(tw) - j, tw[j]))
    if len(sys.argv) > 4:
        runs = []
        for path in sys.argv[3:5]:
            with open(path) as handle:
                runs.append([line for line in handle if line.startswith(('  run ', '  courses with'))])
        if runs[0] != runs[1] or len(runs[0]) != len(before) + 1:
            raise AssertionError('the courses\' printed lines differ, or are not one a course')
    print('PASS Test 104 writes, the model with the rule beside the model without it: %d courses with equal counters; '
          '%d writes to the priorities and the table equal; %d armings equal; at %d stream starts the stop and the '
          'control 0x0002 are not written; at %d wait ends the timer is put back as found (stop, control, reload, '
          'count) where it was stopped with control 0x0002; at %d stream ends outside a wait nothing of the timer is '
          'written where it was stopped and written back; at %d stream ends under an armed wait it is put back' %
          (len(before), count['other'], count['arm'], count['start'], count['wait'], count['idle_end'],
           count['armed_end']))


if __name__ == '__main__':
    sys.exit(main())
