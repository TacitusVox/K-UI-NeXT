#!/usr/bin/env python3
"""Study tool (EDC rule, 5 December 2026). Writes the rule the study
specifies into a COPY of the committed source, under one switch
(TOY_WIRE_SHUT), to measure it: the host model's counts and the built
module's room. It is a prototype for measuring, not the round's source, and
nothing in the repository is changed by it.

usage: python3 -I rule_prototype.py TREE [--row] [--control]

--row adds the report's row and the test number (the round's second
commit). --control adds the control's switch (TOY_WIRE_SHUT_CONTROL): a
build with it answers every sector of a window that takes the EDC as failed,
as an image without a valid EDC would, and labels its report row CD EC."""
import sys
from pathlib import Path

tree = Path(sys.argv[1])
row = '--row' in sys.argv[2:]
control = '--control' in sys.argv[2:]


def once(path, old, new):
    p = tree / path
    text = p.read_text()
    if text.count(old) != 1:
        raise SystemExit('%s: %d matches for %r' % (path, text.count(old), old[:60]))
    p.write_text(text.replace(old, new))


# ---- the switch
once('Makefile.vmu-native-toy-suite', 'TOY_WIRE_WHOSE ?= 0\n',
     'TOY_WIRE_WHOSE ?= 0\n'
     '# Test 105 (SHUT): no window after three in a row were given up at a\n'
     '# sector that failed its check when the low reader read it.\n'
     'TOY_WIRE_SHUT ?= 0\n')
once('Makefile.vmu-native-toy-suite',
     'else ifneq ($(TOY_WIRE_WHOSE),0)\n$(error TOY_WIRE_WHOSE must be 0 or 1)\nendif\n',
     'else ifneq ($(TOY_WIRE_WHOSE),0)\n$(error TOY_WIRE_WHOSE must be 0 or 1)\nendif\n'
     'ifeq ($(TOY_WIRE_SHUT),1)\n'
     'ifneq ($(TOY_WIRE_WHOSE),1)\n'
     '$(error TOY_WIRE_SHUT builds on Test 104: use TOY_WIRE_WHOSE=1)\n'
     'endif\n'
     'TOY_WIRE_SHUT_FLAGS := -DKUI_TOY_WIRE_SHUT=1\n'
     'FLAGS += $(TOY_WIRE_SHUT_FLAGS)\n'
     'NATIVE_FLAGS += $(TOY_WIRE_SHUT_FLAGS)\n'
     'TOY_MOVIE_TEST_FLAGS += $(TOY_WIRE_SHUT_FLAGS)\n'
     'TOY_WIRE_TICK_FLAG += $(TOY_WIRE_SHUT_FLAGS)\n'
     'else ifneq ($(TOY_WIRE_SHUT),0)\n'
     '$(error TOY_WIRE_SHUT must be 0 or 1)\n'
     'endif\n')

# ---- the report's word: in the place of `parity`, which CLEAN builds never write
once('include/kui/toy_wire_report.h',
     '#if KUI_TOY_WIRE_WHOSE && (!KUI_TOY_WIRE_TIMER || KUI_TOY_WIRE_TICK)\n',
     '#ifndef KUI_TOY_WIRE_SHUT\n#define KUI_TOY_WIRE_SHUT 0\n#endif\n'
     '#if KUI_TOY_WIRE_SHUT && !KUI_TOY_WIRE_CLEAN\n'
     '#error "Test 105 keeps its word where CLEAN builds keep none, and its row where they keep the address accepted last"\n'
     '#endif\n'
     '/* Test 105 (SHUT): windows given up one after another at a sector that\n'
     ' * failed its check when the low reader read it, with no sector accepted\n'
     ' * between them, after which no window is opened. */\n'
     'enum { KUI_TOY_WIRE_SHUT_AFTER = 3 };\n'
     '#if KUI_TOY_WIRE_WHOSE && (!KUI_TOY_WIRE_TIMER || KUI_TOY_WIRE_TICK)\n')
once('include/kui/toy_wire_report.h',
     '    uint32_t parity;              /* 1: a sector that arrived whole has consistent parity; 2: not */\n',
     '    union {\n'
     '        uint32_t parity;          /* 1: a sector that arrived whole has consistent parity; 2: not */\n'
     '        /* Test 105 (SHUT), in CLEAN builds, which never write the word\n'
     '         * above. Bits 0-3: the row as the last such window left it (at\n'
     '         * 3 the disc is no source of windows any more). From bit 4:\n'
     '         * such windows. Counted from the reader\'s start or the last\n'
     '         * statistics reset, as every counter here. */\n'
     '        uint32_t shut;\n'
     '    };\n')

# ---- a window given up at the stall limit by a programmed sector's check.
# The row is kept where the address of the sector accepted last is kept: an
# address is 150 at least, so 1 to 3 there say that no sector was accepted
# since that many such windows. Nothing is added where a sector is accepted.
once('src/loader/toy_wire_ahead.inc',
     '    k->solid=why==KUI_TOY_WIRE_STOP_SECTOR?A.verified+1u:0u;\n'
     '    if(A.error)return;\n',
     '#if KUI_TOY_WIRE_SHUT\n'
     '    /* Test 105: the window is about to be given up at a sector that\n'
     '     * failed its check when the low reader read it whole (the mark of\n'
     '     * the rewind before stands at it). One more in the row, or the\n'
     '     * row\'s first if a sector was accepted since the last such window:\n'
     '     * the address of the sector accepted last then stands here. */\n'
     '    if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u &&\n'
     '       k->stalls>=TOY_WIRE_STALL_LIMIT && !A.error) {\n'
     '        k->head_fad=k->head_fad<KUI_TOY_WIRE_SHUT_AFTER?k->head_fad+1u:1u;\n'
     '        k->report.shut=((k->report.shut&~UINT32_C(15))+16u)|k->head_fad;\n'
     '        /* At three the disc is no source of windows for the rest of\n'
     '         * the session: every request is then one the dispatcher does\n'
     '         * not select, as on a disc whose data track is not raw. */\n'
     '        if(k->head_fad==KUI_TOY_WIRE_SHUT_AFTER)C.suite_source=0u;\n'
     '    }\n'
     '#endif\n'
     '    k->solid=why==KUI_TOY_WIRE_STOP_SECTOR?A.verified+1u:0u;\n'
     '    if(A.error)return;\n')
once('src/loader/toy_wire_ahead.inc',
     '    uint32_t head_fad;            /* the address of the sector accepted last */\n',
     '    /* The address of the sector accepted last. Test 105 (SHUT): or, from\n'
     '     * 1 to KUI_TOY_WIRE_SHUT_AFTER, the windows given up in a row since\n'
     '     * then (toy_wire_rewind); an address is 150 at least. */\n'
     '    uint32_t head_fad;\n')

if row or control:
    once('Makefile.vmu-native-toy-suite',
         'else ifeq ($(TOY_WIRE_WHOSE),1)\nTOY_WIRE_TEST := 104\n',
         'else ifeq ($(TOY_WIRE_SHUT),1)\nTOY_WIRE_TEST := 105\n'
         'else ifeq ($(TOY_WIRE_WHOSE),1)\nTOY_WIRE_TEST := 104\n')
    once('src/loader/toy_suite_report_save.inc',
         '    toy_report_short(at,end,"CD TF A B",(uint32_t[]){w->timers.first[0],w->timers.first[1]},2u);\n#endif\n',
         '    toy_report_short(at,end,"CD TF A B",(uint32_t[]){w->timers.first[0],w->timers.first[1]},2u);\n#endif\n'
         '#if KUI_TOY_WIRE_SHUT\n'
         '    /* Test 105 (SHUT). OW: windows opened for ordinary reads. ER:\n'
         '     * windows given up for an error of any kind. BAD: sectors that\n'
         '     * failed their check. LB: sampled sectors that failed the EDC.\n'
         '     * ST: the rule\'s word (include/kui/toy_wire_report.h). SRC:\n'
         '     * 1 while the disc is a source of windows, 0 once the rule has\n'
         '     * ended that (or it never was one). The control\'s row is CD EC. */\n'
         '    toy_report_short(at,end,KUI_TOY_WIRE_SHUT_CONTROL?"CD EC OW ER BAD LB ST SRC":"CD E OW ER BAD LB ST SRC",\n'
         '        (uint32_t[]){w->other_windows,w->drops[KUI_TOY_WIRE_DROP_ERROR]+ra->stats.abandoned,\n'
         '            w->check_bad,w->light_bad,w->shut,ra->suite_source},6u);\n'
         '#endif\n')
    once('include/kui/toy_wire_report.h',
         'enum { KUI_TOY_WIRE_SHUT_AFTER = 3 };\n',
         'enum { KUI_TOY_WIRE_SHUT_AFTER = 3 };\n'
         '#ifndef KUI_TOY_WIRE_SHUT_CONTROL\n#define KUI_TOY_WIRE_SHUT_CONTROL 0\n#endif\n'
         '#if KUI_TOY_WIRE_SHUT_CONTROL && !KUI_TOY_WIRE_SHUT\n'
         '#error "the control is Test 105\'s: build it with TOY_WIRE_SHUT=1"\n'
         '#endif\n')
if control:
    once('Makefile.vmu-native-toy-suite',
         'TOY_WIRE_SHUT_FLAGS := -DKUI_TOY_WIRE_SHUT=1\n',
         'TOY_WIRE_SHUT_CONTROL ?= 0\n'
         'ifeq ($(TOY_WIRE_SHUT_CONTROL),1)\n'
         'TOY_WIRE_SHUT_FLAGS := -DKUI_TOY_WIRE_SHUT=1 -DKUI_TOY_WIRE_SHUT_CONTROL=1\n'
         'else ifeq ($(TOY_WIRE_SHUT_CONTROL),0)\n'
         'TOY_WIRE_SHUT_FLAGS := -DKUI_TOY_WIRE_SHUT=1\n'
         'else\n'
         '$(error TOY_WIRE_SHUT_CONTROL must be 0 or 1)\n'
         'endif\n')
    once('src/loader/toy_wire_ahead.inc',
         '    if(raw[15]!=1u || !kui_sector_edc_valid_at(raw,lba+150u)) {\n'
         '        ++k->report.check_bad;\n        return false;\n    }\n    if(lost) {\n',
         '    /* The control answers every sector that takes the EDC as failed. */\n'
         '    if(KUI_TOY_WIRE_SHUT_CONTROL || raw[15]!=1u || !kui_sector_edc_valid_at(raw,lba+150u)) {\n'
         '        ++k->report.check_bad;\n        return false;\n    }\n    if(lost) {\n')
print('patched', tree, 'with', ', '.join(w for w, on in (('the rule', True), ('the row', row), ('the control', control)) if on))
