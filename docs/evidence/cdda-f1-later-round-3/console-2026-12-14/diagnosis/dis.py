# SPDX-License-Identifier: GPL-3.0-only
# Disassemble a window of a program read in place: python3 -I reads the file,
# writes only the window to a temporary file under /dev/shm, runs the SH-4
# objdump on it and deletes it. Output goes to stdout. It was kept in a
# temporary tree, since removed; the evidence keeps addresses only.
# usage: python3 -I dis.py <corpus> <id number, e.g. 206> <from> <to>
import sys, os, subprocess, tempfile, re
C, k, lo, hi = sys.argv[1], sys.argv[2], int(sys.argv[3], 16), int(sys.argv[4], 16)
D = [d for d in os.listdir(os.path.join(C, 'games')) if d.startswith(k + '-')]
assert len(D) == 1, D
d = os.path.join(C, 'games', D[0])
name = open(os.path.join(d, 'IP.BIN'), 'rb').read(0x70)[0x60:0x70].decode('ascii', 'replace').strip()
LOAD = 0x8c010000
b = open(os.path.join(d, name), 'rb').read()
lo &= ~1; hi = min(hi, LOAD + len(b))
fd, tmp = tempfile.mkstemp(dir='/dev/shm', suffix='.bin')
try:
    os.write(fd, b[lo - LOAD:hi - LOAD]); os.close(fd)
    out = subprocess.run(['sh4-linux-gnu-objdump', '-D', '-b', 'binary', '-m', 'sh4', '-EL',
                          '--adjust-vma=0x%x' % lo, tmp], capture_output=True, text=True).stdout
finally:
    os.unlink(tmp)
for line in out.splitlines():
    if re.match(r'^\s*[0-9a-f]+:\t', line): print(line.strip())
