#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The figures of docs/boot-disc-measure.md and docs/boot-disc-study.md, worked out from the console report next to this
file. The 25 and 304 ms are the card's first contact on 24 December; the sizes are those of the named files."""
import os, re
t=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'diagnostics.txt')).read()
MIB=1048576
def f(p,n=1): return [float(x) for x in re.search(p,t).groups()][:n] if n>1 else float(re.search(p,t).group(1))
today,cached,burst=f(r'Copy 1 MiB: today ([\d.]+), cached ([\d.]+), burst ([\d.]+)',3)
crc,starter=f(r'Check 1 MiB: K-UI ([\d.]+), starter ([\d.]+)',2)
snd,vid,ram=f(r'Clear: sound 2 MiB ([\d.]+), video 8 MiB ([\d.]+), RAM 1 MiB ([\d.]+)',3)
main,pic=f(r'Start: main ([\d.]+), picture ([\d.]+)',2)
la,lb,lc,ld=f(r'Load K-UI: today ([\d.]+), ([\d.]+); whole pieces ([\d.]+), ([\d.]+)',4)
search=f(r'search for the card record ([\d.]+)')
read1=f(r'CD copy 1: \d+ KiB/s, read ([\d.]+)'); chk1=f(r'CD copy 1: .*check ([\d.]+)')
sizes={'9697e21d4a05 (on the card)':4039868,'e842d183f6c4 (new menus)':4112572}
prog=1043096
for n,b in sizes.items():
    m=b/MIB
    print(f'{n}: copy today {today*m:.0f}, cached {cached*m:.0f}, burst {burst*m:.0f}; check {crc*m:.0f}; hand-over with both clears {today*m+snd+vid:.0f} ms')
m=4039868/MIB
starterload=read1+chk1; start=2.7*ram+main+pic
print(f'starter: read {read1:.0f} + checks {chk1:.0f} = {starterload:.0f} ms')
print(f'boot program: RAM clear {2.7*ram:.0f} + main {main:.0f} + picture {pic:.0f} = {start:.0f} ms; library clears in it {snd+vid:.0f}, + 10 ms pause; rest {main-snd-vid-10:.0f}')
card=25+304+4.7+la+search
print(f'card: 25 + 304 + 5 + load {la:.0f} + search {search:.0f} = {card:.0f} ms')
jump=today*m+snd+vid
print(f'jump: copy {today*m:.0f} + sound {snd:.0f} + video {vid:.0f} = {jump:.0f} ms')
total=starterload+start+3000+card+jump
print(f'TOTAL starter read .. K-UI first instruction: {total:.0f} ms; from the picture: {3000+card+jump:.0f} ms')
per=starterload/prog
print(f'CD cost per 1000 bytes of boot program {per*1000:.2f} ms')
lean=101370*per+2640111/MIB*ram
print(f'row 9: 101,370 bytes {101370*per:.0f} + memory {2640111/MIB*ram:.0f} + dead parts {15000*per:.0f}..{25000*per:.0f} = {lean+15000*per:.0f}..{lean+25000*per:.0f} ms')
pics=(229288,226133,195613)
print('row 9, one picture:',[round((sum(pics)-p)*per) for p in pics],'ms; pictures share of program',sum(pics)/prog)
r8copy=(today*m-cached*m,today*m-burst*m)
print(f'row 8: copy {r8copy[0]:.0f}..{r8copy[1]:.0f}; whole pieces {la-lc:.0f}; search up to {search:.0f}')
print(f'clears: one pair {snd+vid:.0f}, three pairs {3*(snd+vid):.0f}, the two of the disc program {2*(snd+vid):.0f}, + pause 10')
for k,b in (('K-UI e842 from CD',4112636),('folder 38.6 MB',38600000)):
    print(k,[f'{b/1024/s:.1f} s' for s in (608,679)])
row7=1043160/1024
print(f'row 7 today: read {row7/1400*1000:.0f}..{row7/1480*1000:.0f}, check {crc*prog/MIB:.0f}, search {search*prog/4039868:.0f}, copy {today*prog/MIB:.0f}, clears {snd+vid:.0f}, start {2.7*ram+main:.0f}')
print(f'packed K-UI: unpack 117.7M instr at the picture rate: {117.735622/17.236873*76.7:.0f}..{117.735622/17.236873*87.0:.0f} ms; read saved {(4011260-2943999)/1024/1480*1000:.0f}..{(4011260-2943999)/1024/1400*1000:.0f} ms')
print('card reading share of the clock limit', 1480/1526, 1400/1526)
