#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Usage: B2_CORPUS=/absolute/path/to/unpacked bash verify.sh /path/to/K-UI-NeXT
set -euo pipefail
R=$(realpath "$1")
SOURCE=$(cd "$(dirname "$0")" && pwd)
unset VMU DUMP PRELOAD PACKAGED
export B2_CORPUS=$(realpath "${B2_CORPUS:?}")
W=$(mktemp -d)
trap 'rm -rf -- "$W"' EXIT
cp "$SOURCE"/{build.sh,compare.py,packaged.py,paths.py,run.sh,tail.sh,trace.sh} "$W/"
cd "$W"
python3 -I paths.py "$R" > paths.tsv
bash build.sh "$R"
bash run.sh "$R"
mkdir real
cp paths.tsv real/
(cd real && PACKAGED=1 bash ../build.sh "$R" && bash ../run.sh "$R")
bash trace.sh "$R"
python3 -I compare.py "$R" | tee checked.txt
bash tail.sh "$R"
diff -u "$SOURCE/checked.txt" checked.txt
(cd "$W" && sha256sum -c "$SOURCE/rows.sha256")
