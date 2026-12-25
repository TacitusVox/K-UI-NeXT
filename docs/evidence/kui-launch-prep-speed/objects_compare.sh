#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI launch-preparation speed-up, the merge comparison's object step: every K-UI object of two builds (build/dc in
# two worktrees), debug sections and .comment removed (they carry the worktree's path), compared byte for byte; for
# the objects that differ, the build label (12-digit ID, and the same text split by the compiler) masked.
# usage: objects_compare.sh OLD_WORKTREE OLD_ID NEW_WORKTREE NEW_ID SCRATCH
OC=/home/user/K-UI-NeXT/.deps/sh-elf/bin/sh-elf-objcopy
A=$1/build/dc; B=$3/build/dc; T=$(mktemp -d $5/tmp/obj.XXXXXX); mkdir -p $T/a $T/b
(cd $A && find . -name '*.o' | sort) > $T/la; (cd $B && find . -name '*.o' | sort) > $T/lb
cmp -s $T/la $T/lb && echo "object lists equal: $(wc -l < $T/la) objects" || echo "OBJECT LISTS DIFFER"
n=0
while read o; do f=$(echo $o | tr / _)
  $OC --strip-debug -R .comment $A/$o $T/a/$f; $OC --strip-debug -R .comment $B/$o $T/b/$f
  if ! cmp -s $T/a/$f $T/b/$f; then n=$((n+1))
    python3 -I -c "
import sys
a=bytearray(open(sys.argv[1],'rb').read()); b=bytearray(open(sys.argv[2],'rb').read()); o,n=sys.argv[3],sys.argv[4]
def m(d,id):
    for part in (id,id[:8],id[8:]):
        i=d.find(part.encode())
        while i>=0: d[i:i+len(part)]=b'#'*len(part); i=d.find(part.encode(),i+1)
    return d
a,b=m(a,o),m(b,n)
d=[i for i in range(min(len(a),len(b))) if a[i]!=b[i]]
print('differs: %s (%d and %d bytes); after masking the label: %d bytes differ' % (sys.argv[5],len(a),len(b),len(d)+abs(len(a)-len(b))))" $T/a/$f $T/b/$f $2 $4 $o
  fi
done < $T/la
echo "objects differing before masking: $n"
D=$(basename $T); rm -rf "${5:?}/tmp/${D:?}"
