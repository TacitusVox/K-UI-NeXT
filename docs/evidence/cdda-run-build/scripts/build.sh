#!/bin/bash
# usage: build.sh NAME [make vars...]   C1's recipe into /home/user/build/NAME (build number 0c3dccf39d6a)
NAME=$1; shift
cd /home/user/K-UI-NeXT || exit 1
source .deps/kos/environ.sh >/dev/null 2>&1
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1 MAKEFLAGS=-j4
B=/home/user/build/$NAME
rm -rf $B
make -f Makefile.vmu-native-toy-suite-sci3-test $(/home/user/scripts/c1args.sh) BUILD_ID=0c3dccf39d6a BUILD=$B KUI_SCI3=1 "$@" $B/retail-toy-test-105.kui > /home/user/logs/$NAME.log 2>&1; rc=$?
echo "rc=$rc"; grep -n "error:\|Error \|warning:\|undefined reference\|overlaps\|will not fit\|ASSERT\|\*\*\*" /home/user/logs/$NAME.log | cut -c1-300 | head -20
ls -la $B/retail-toy-test-105.kui 2>/dev/null && sha256sum $B/retail-toy-test-105.kui $B/resident-sci.bin $B/native-ra-aux.bin $B/native-worker.bin 2>/dev/null
