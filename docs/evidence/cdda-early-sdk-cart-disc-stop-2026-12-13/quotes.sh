#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Short instruction quotes behind the study's claims: K-UI's low resident (the
# round's local build, equal to the delivered bytes) and a few lines of CART's
# disc library. Only the listed addresses are printed, never a whole routine,
# and without the raw instruction bytes.
# usage: quotes.sh <build/cart-new> <CART 1ST_READ.BIN>
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
B=${1:?}; P=${2:?}
pick() { grep -E "^ *($1):" | sed 's/\t/ /g;s/  */ /g'; }
echo "== low resident (resident-sci.elf): the GD hook sets its stack, then calls the dispatch"
sh-elf-objdump -d --no-show-raw-insn --start-address=0x8c0071ec --stop-address=0x8c007232 $B/resident-sci.elf |
  pick '8c0071ec|8c0071ee|8c0071f6|8c0071f8|8c007204|8c00720a|8c007226|8c007228|8c00722c'
echo "== the dispatch's prologue: eight pushes (r8..r14, pr) and 12 bytes"
sh-elf-objdump -d --no-show-raw-insn --start-address=0x8c006d10 --stop-address=0x8c006d32 $B/resident-sci.elf |
  pick '8c006d10|8c006d12|8c006d1e|8c006d22|8c006d26|8c006d30'
echo "== check A (service.error == 1 and toy_suite_active == 0), then the one jsr to the low failure"
sh-elf-objdump -d --no-show-raw-insn --start-address=0x8c006e8a --stop-address=0x8c006eac $B/resident-sci.elf |
  pick '8c006e8a|8c006e8c|8c006e8e|8c006e90|8c006e92|8c006e96|8c006e98|8c006e9a|8c006e9c|8c006e9e|8c006ea4|8c006ea6|8c006eaa'
echo "== the low failure's prologue: eight pushes and 8 bytes"
sh-elf-objdump -d --no-show-raw-insn --start-address=0x8c005ad0 --stop-address=0x8c005ae8 $B/resident-sci.elf |
  pick '8c005ad0|8c005adc|8c005ae0|8c005ae4'
echo "== every reference to the low failure (8c005ad0)"
sh-elf-objdump -d --no-show-raw-insn $B/resident-sci.elf | grep -E '8c005ad0' | grep -v '^8c005ad0' | sed 's/\t/ /g;s/  */ /g'
X="sh-elf-objdump -b binary -m sh4 -EL --adjust-vma=0x8C010000 --no-show-raw-insn -D"
echo "== CART: the CHECK driver (slot 4) maps the BIOS status; only status 3 gives 7"
$X --start-address=0x8C0BCB02 --stop-address=0x8C0BCB3E $P |
  pick '8c0bcb06|8c0bcb0c|8c0bcb10|8c0bcb14|8c0bcb18|8c0bcb1a|8c0bcb1c|8c0bcb38|8c0bcb3a'
echo "== CART: the server goes to slot 9 (function 7) only on code 7"
$X --start-address=0x8C08FA16 --stop-address=0x8C08FB28 $P |
  pick '8c08fa16|8c08fa18|8c08fa1a|8c08fb20|8c08fb22|8c08fb24'
echo "== CART: the only REQ_STAT call (slot 18): three fixed pointers and request+4"
$X --start-address=0x8C08FAD0 --stop-address=0x8C08FAEC $P |
  pick '8c08fad0|8c08fad2|8c08fade|8c08fae2|8c08fae4|8c08fae6|8c08fae8|8c08faea'
echo "== CART: the GET_VERS call (slot 19, offset 76) and a false slot-19 match of the scan"
$X --start-address=0x8C08FDFA --stop-address=0x8C08FE08 $P | pick '8c08fdfa|8c08fe00|8c08fe02|8c08fe04|8c08fe06'
$X --start-address=0x8C08EBA0 --stop-address=0x8C08EBB6 $P | pick '8c08eba0|8c08ebac|8c08ebb0|8c08ebb2'
echo "== CART: the four state-8 sites set request+4 (r14+4) to a fixed word"
$X --start-address=0x8C0907CA --stop-address=0x8C0907D4 $P | pick '8c0907ca|8c0907d2'
$X --start-address=0x8C09089E --stop-address=0x8C0908A4 $P | pick '8c09089e|8c0908a2'
$X --start-address=0x8C090946 --stop-address=0x8C09094C $P | pick '8c090946|8c09094a'
$X --start-address=0x8C090A2C --stop-address=0x8C090A3A $P | pick '8c090a2c|8c090a38'
echo "== CART: two request builders keep the parameter block at their stack top (r14 = r15 = r5)"
$X --start-address=0x8C0BCCA8 --stop-address=0x8C0BCCB8 $P | pick '8c0bcca8|8c0bccaa|8c0bccae|8c0bccb0|8c0bccb2|8c0bccb6'
$X --start-address=0x8C0BCD1A --stop-address=0x8C0BCD2C $P | pick '8c0bcd1a|8c0bcd20|8c0bcd22|8c0bcd24|8c0bcd2a'
