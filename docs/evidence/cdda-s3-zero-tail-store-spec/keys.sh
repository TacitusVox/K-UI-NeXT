#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# S3 spec, step 0 (spec 3.5): every K-UI that names a GMCACHE file. In this repository's history up to COMMIT and in
# every local and remote-tracking branch: the commits that add or remove the GMCACHE path in src/, and the key
# domain text of every version of src/apps/games_native_repeat.inc; then where S3's domain first differs.
# usage: keys.sh REPO COMMIT
R=${1:?}; C=${2:?}; cd "$R"
echo "# commits under src/ that add or remove 'GMCACHE' (git log -S), up to $C:"
git log -S'GMCACHE' --format='  %h %ad %s' --date=short "$C" -- src
echo "# key domains in every version of src/apps/games_native_repeat.inc up to $C ($(git log --format=%h "$C" -- src/apps/games_native_repeat.inc | wc -l) versions):"
for c in $(git log --format=%h "$C" -- src/apps/games_native_repeat.inc); do git show "$c:src/apps/games_native_repeat.inc" | grep -o 'char domain\[\]="[^"]*"'; done | sort | uniq -c | sed 's/^/ /'
n=0; for r in $(git for-each-ref --format='%(refname:short)' refs/heads refs/remotes); do
  git cat-file -e "$r:src/apps/games_native_repeat.inc" 2>/dev/null && { n=$((n+1)); git show "$r:src/apps/games_native_repeat.inc" | grep -o 'char domain\[\]="[^"]*"'; }; done > "${TMPDIR:-/tmp}/keys.$$"
echo "# key domains at the $n branch heads (of $(git for-each-ref refs/heads refs/remotes | wc -l)) that hold the file:"
sort "${TMPDIR:-/tmp}/keys.$$" | uniq -c | sed 's/^/ /'; rm -f "${TMPDIR:-/tmp}/keys.$$"
python3 -I -c "
a=b'K-UI complete native reader proof v1\0'; b=b'K-UI zero-tail row record 1\0'
i=next(k for k in range(min(len(a),len(b))) if a[k]!=b[k])
print('# every older key hashes %d bytes %r first; S3 hashes %r first; they differ at byte %d (%r, %r)'%(len(a),a,b,i,a[i:i+1],b[i:i+1]))"
