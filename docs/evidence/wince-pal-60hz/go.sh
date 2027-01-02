#!/bin/bash
# go.sh NAME DISC SECONDS CABLE BROADCAST REGION : standalone Flycast under Xvfb, a picture every STEP s. cable 3 TV, 0 VGA
n=$1;d=$2;s=$3;C4=${4:-3};C5=${5:-0};C6=${6:-1};r=~/w/emu/runs/$n;rm -rf $r;mkdir -p $r/c $r/d $r/run;D=$((100+RANDOM%800))
Xvfb :$D -screen 0 640x480x24 >/dev/null 2>&1 & X=$!
sleep 1;export DISPLAY=:$D XDG_RUNTIME_DIR=$r/run XDG_CONFIG_HOME=$r/c XDG_DATA_HOME=$r/d HOME=$r
mkdir -p $r/c/flycast $r/d/flycast
cat > $r/c/flycast/emu.cfg <<C
[config]
Dreamcast.Cable = $C4
Dreamcast.Broadcast = $C5
Dreamcast.Region = $C6
Dreamcast.Language = 1
UseReios = yes
pvr.rend = 0
rend.ThreadedRendering = no
rend.vsync = no
[window]
width = 640
height = 480
[audio]
backend = null
[input]
device1 = 0
device1.1 = 1
device1.2 = 1
maple_sdl_keyboard = 0
maple_sdl_mouse = 4
[log]
REIOS = yes
GDROM = yes
Verbosity = 4
LogToConsole = yes
C
mkdir -p $r/c/flycast/mappings
for m in SDL_Keyboard.cfg 'SDL_Default Keyboard.cfg' SDL_Keyboard_arcade.cfg;do printf '[digital]\nbind0 = 27:btn_a\nbind1 = 6:btn_b\nbind2 = 22:btn_x\nbind3 = 7:btn_y\nbind4 = 40:btn_start\nbind5 = 82:btn_dpad1_up\nbind6 = 81:btn_dpad1_down\nbind7 = 80:btn_dpad1_left\nbind8 = 79:btn_dpad1_right\nbind9 = 43:btn_menu\n\n[emulator]\ndead_zone = 10\nmapping_name = Keyboard\nrumble_power = 100\nversion = 3\n' > "$r/c/flycast/mappings/$m";done
/opt/flycast/flycast $d >$r/log 2>&1 & F=$!
[ -n "$KEYS" ] && python3 /root/w/emu/keys.py "$KEYS" >>$r/keys 2>&1 &
t=0;while [ $t -lt $s ] && kill -0 $F 2>/dev/null;do sleep ${STEP:-5};t=$((t+${STEP:-5}));import -window root $r/p$(printf %03d $t).png;done
[ -n "$RAM" ] && python3 -I /root/w/emu/ram.py $n $r/ram.bin;kill -0 $F 2>/dev/null && echo alive || echo ended at $t;kill $F $X;pkill -P $$ python3;sleep 1;kill -9 $F $X 2>/dev/null;exit 0
