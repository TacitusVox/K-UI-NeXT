#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI launch-preparation speed-up, room (docs/kui-launch-prep-speed-spec.md 3.7; the owner accepted a second 8 KiB
# step on 15 December 2026, under round 3's crossing rule, docs/cdda-f1-later-round-3-room.md 5): the S2 spec's
# room.py on CONTROL dc992ce6b025 (the base) and the new K-UI, then each object's .text growth from the two link
# maps (mapobj.py).
# usage: room.sh CONTROL.elf CONTROL.kui CONTROL.map NEW.elf NEW.kui NEW.map
H=$(cd "$(dirname "$0")" && pwd)
python3 -I $H/../cdda-s2-prefix-sha-spec/room.py /home/user/K-UI-NeXT/.deps/sh-elf/bin/sh-elf-readelf \
    control-dc992ce6b025=$1,$2 new-4d8a905eaea2=$4,$5
python3 -I $H/mapobj.py $3 $6
