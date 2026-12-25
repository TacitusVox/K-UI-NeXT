#!/usr/bin/env python3
"""Write the measuring sketch sci3-toy-sketch.c from sci3.c (814d9fb7): KUI_SCI3_SLICE's waits on the
CD music low reader's own fields (token_bounded, token_budget) and API (kui_sci_stream_token_budget,
kui_sci_stream_token_pending), as cdda-sci3-port-spec.md section 4.2 describes. Sizes only: it is not
the option's code and nothing here runs. Also writes sci3-n0.c: SCI3 as it is plus an empty
kui_sci_stream_token_budget, the least the CD music New resident needs to link (a floor, not a reader).
usage: make_toy_sketch.py SCI3_C OUTDIR"""
import sys, pathlib
src, out = sys.argv[1], pathlib.Path(sys.argv[2])
text = pathlib.Path(src).read_text()
def sub(old, new, count=1):
    global text
    if text.count(old) != count:
        sys.exit("expected %d of: %s" % (count, old[:70]))
    text = text.replace(old, new)
sub("""#if KUI_SCI3_SLICE
/* The sliced waits' own words,""", """#if KUI_SCI3_SLICE && KUI_TOY_SUITE_ASYNC_DEMAND
/* SKETCH: the CD music low reader's contract. The budget and its switch are
 * the fields the auxiliary and the scheduler already write and read. */
enum { POLLED = 2, STOP_FAILED = 4 };
#define WAIT_LEFT(s) ((s)->saved[0])
#define WAIT_LBA(s) ((s)->saved[1])
#define BUDGET(s) ((s)->token_budget)
#define BOUNDED(s) ((s)->token_bounded)
#define UNBIND(s) do { (s)->token_bounded = 0; (s)->toy_suite_active &= (uint8_t)~(8u | 16u); } while(0)
#define FLAGS(s) ((s)->wire[0])
#elif KUI_SCI3_SLICE
#define BOUNDED(s) (FLAGS(s) & SLICED)
#define UNBIND(s) (FLAGS(s) &= (uint8_t)~SLICED)
/* The sliced waits' own words,""")
sub("        if(FLAGS(s) & SLICED) {", "        if(BOUNDED(s)) {")
sub("""void kui_sci3_budget(uint32_t bytes);
void kui_sci3_budget(uint32_t bytes) {
    struct kui_sci_stream_state *s = state_base();
    BUDGET(s) = bytes;
    FLAGS(s) = (uint8_t)(bytes ? FLAGS(s) | SLICED : FLAGS(s) & ~SLICED);
}""", """#if KUI_TOY_SUITE_ASYNC_DEMAND
void kui_sci_stream_token_budget(bool bounded) {
    struct kui_sci_stream_state *s = state_base();
    s->token_bounded = bounded;
    s->token_budget = KUI_SCI_STREAM_TOKEN_SLICE;
}
bool kui_sci_stream_token_pending(void) { return state_base()->state == TOKEN_WAIT; }
#else
void kui_sci3_budget(uint32_t bytes);
void kui_sci3_budget(uint32_t bytes) {
    struct kui_sci_stream_state *s = state_base();
    BUDGET(s) = bytes;
    FLAGS(s) = (uint8_t)(bytes ? FLAGS(s) | SLICED : FLAGS(s) & ~SLICED);
}
#endif""")
sub("    FLAGS(s) &= (uint8_t)~SLICED; /* a stop finishes its card work in one visit */",
    "    UNBIND(s); /* a stop finishes its card work in one visit */")
(out / "sci3-toy-sketch.c").write_text(text)
(out / "sci3-n0.c").write_text('/* Floor only: SCI3 as it is, and the one symbol the CD music New resident\n'
    ' * still needs to link. Not a reader: its waits are never sliced. */\n'
    '#include "%s"\nvoid kui_sci_stream_token_budget(bool bounded) { (void)bounded; }\n' % pathlib.Path(src).resolve())
print("wrote", out / "sci3-toy-sketch.c", out / "sci3-n0.c")
