#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# ../cdda-cl-batch2-failure/trial_route.py on the rows of one reader letter only (its text otherwise as it is).
# usage: one_trial_row.sh LETTER TREE MAKELOG OUT KITDIR...   (TREE as for b1_trial_route.py)
set -e
H=$(cd "$(dirname "$0")" && pwd); O=$(dirname "$H")/cdda-cl-batch2-failure; T=$(mktemp -d); trap 'rm -rf "${T:?}"' EXIT
k=$1; shift
sed "s/&trial_(\\\\w)/\&trial_($k)/; s|^HERE = .*|HERE = Path('$O')|" "$O/trial_route.py" > "$T/t.py"
grep -q "&trial_($k)" "$T/t.py"
python3 -I "$T/t.py" "$@"
