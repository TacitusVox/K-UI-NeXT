# Test 90: the review

One independent reviewer, a subagent of the session that wrote the change,
on this machine, given the commit (`4344b157`), the sources and the host
tests and told to report concrete defects only. Not a console test.

Found sound, by reading and by runs of the host model: no write to the
chip; nothing between the driver's count and its TMU0 read; the early
reads cost the bus no more than Test 89's two did and the late come after
the fill, so neither cuts the ring's work short; the down-counter and
modulo-256 arithmetic, the stop and the report's 16-bit fields; no pair
of reads from two looks (the bus's `ok` only ever falls within a
heartbeat); no pair within PAIR_TICKS spans a turn of a count at any
prescale (4,524 ticks at prescale 0 with TMU0 slow); the tool's rates
(`chip = hz * 0.9975`), and Test 89's reports read as before.

Its findings, and what was done (`dec1a529`, tests and tool only; the
module's bytes are unchanged):

| Finding | Done |
|---|---|
| PAIR_TICKS never acted in the model: no look ran past it, so a wrong limit passed | Every heartbeat is held to the study a pair at a time, and a scenario of a card that takes 1,500 ticks a block makes 207 long pairs, none summed; a mutation raising the limit past a turn is caught |
| F1's late bytes were checked only at rest, where early and late agree; storing the early bytes in their place passed | The first look's words are held to the heartbeat that kept them, in every build; that mutation is caught |
| A look whose late reads fail part way is not made by the model | Not made. By the reviewer's reading the reset it would exercise is redundant |
| The report does not say whether a look read all six words, so F1's late bytes can read as a real 00 | The tool says so when no tick of any pair was summed |
| The tool called "no pair" under 16 ticks, and "does not count" after a few ms | Its wording: "or under 16 ticks of them"; under 0.2 s of pairs, "too little to say" |
| ADPCM 0 room not linked by the reviewer (no SH-4 toolchain in its run) | Linked here: 160 bytes left |
