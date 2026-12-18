#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
set -eo pipefail
here=$(cd "$(dirname "$0")" && pwd)
cd "${1:?clean GUI checkout}"
export PYTHONDONTWRITEBYTECODE=1 KUI_SCI2_RIPPER=1
unset GUI_HYDRO_US
rev=$(git rev-parse --short=12 HEAD)
[[ $rev = 07f863a119b8 ]]
test -z "$(git status --porcelain)"
python3 tools/check_gui_lines.py --no-fetch
python3 tools/stage_distribution.py --output build/test-stage
sed "s|make -j2 -f Makefile.dc |make -j${JOBS:-3} -f Makefile.dc -f $here/gui-size.mk |" tools/build_distribution_gui.sh | bash -s -- --candidate
python3 tools/runtime_package.py build build/kui-runtime.elf build/test.kui --build-id "$rev"
python3 tools/stage_distribution.py --verify-gui build/test.kui --stage build/test-stage
python3 tests/test_sci2_gui_link.py
