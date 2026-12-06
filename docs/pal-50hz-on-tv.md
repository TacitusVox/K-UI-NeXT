# PAL games on a TV cable: the low 50 Hz picture (study)

6 December 2026. Read-only study at the owner's request ("Let's go with 2
so we don't have to deal with this in the future"), after Monaco started
under the hook put-back reader with its picture "like 1/3 low, just like
Giga Wing" ([cdda-hook-putback.md](cdda-hook-putback.md), "Console
result"). Nothing is built from it.

Inputs, the owner's uploads (not committed):
- Monaco Grand Prix Racing Simulation 2 On-line, T-45006D50, V1.002 (PAL),
  `1ST_READ.BIN` 2,092,772 bytes, SHA-256
  `daa1baecf40a2358b79934a050615ec5601ef0c708c68f196d3749cb020e63ad`;
- Giga Wing, T7008D 50, V1.000 (PAL), `1ST_READ.BIN` 1,551,232 bytes,
  SHA-256 `c100cf78ffbad77407fd1a29f0d002f0c9827f2d5fc7828dcc203c651b04c240`.

Both IP.BINs carry only the `E` area symbol. Tags: [program] the game's
machine code, read statically; [code] this repository; [inference].

## Answer

**The 50 Hz picture is each game's own choice on a TV cable. K-UI and the
readers do not cause it and today do nothing to change it.** On the
owner's set a 50 Hz picture shows about a third low. Both games contain a
complete 60 Hz path, so a fix is possible in principle, but it would be a
new kind of game patch, the owner's decision (below).

## Monaco: 50 Hz is forced on every TV cable

Step 5 of Monaco's start-up (`8C0CED40`) [program]:
1. stores the constant `'2'` (Europe) at `8C308818`;
2. calls the SDK's system-setting read (`8C1912F0`), which writes the
   console's setting into `8C30881C`;
3. immediately stores 1 into `8C30881C`, over that result;
4. reads the cable (`8C117864`, the SDK cable check: port A bits 8–9).
   VGA: mode 0. Otherwise, if `8C308818` is `'2'`: mode 2 with step
   `0x51F`; else mode 1 with step `0x444`.

Nothing between steps 1 and 4 changes `8C308818`, so the comparison at
`8C0CED7E` (`cmp/eq #50`) always holds: **mode 2, 50 Hz, on every TV
cable, on any console.** Mode 1 is the game's 60 Hz path; its step `0x444`
against `0x51F` is 1092/1311, i.e. 50/60, a per-frame time step
[inference]. So Monaco is built to run at the right speed at 60 Hz; it just
never picks it on a TV.

## Giga Wing PAL: a 50/60 Hz flag, 50 Hz by default

[program]
- At start-up (`8C02D394`): VGA gets mode 1; a TV cable gets mode `0x3A`.
- A routine at `8C02D296` re-reads the cable and switches the picture: on
  a TV cable, mode `0x3A` when the flag at `8C0E2860` is 0 and mode `0x38`
  when it is set.
- The same flag picks 240 or 200 frames for a timed wait (`8C02DE76`),
  60/50 again. So a set flag means 60 Hz and a clear flag 50 Hz
  [inference]; about 70 places read it.
- The flag is 0 in the file, and a simple search found no store to it.
- **The owner, 6 December:** "Giga Wing you can select the refresh rate at
  start, but it starts in 50hz mode so you can't see the bottom of the
  screen (where 60hz exists). I just guessed and it worked." So the game
  has its own 50/60 Hz choice at start; on this set its 60 Hz entry falls
  in the part of the 50 Hz picture that is cut off [console].

## What a fix would be (not designed, not built)

K-UI's automatic VGA catalog ([automatic-vga.md](automatic-vga.md)) patches
a matched game in RAM before it starts, but only with a VGA cable [code].
A 60 Hz fix for TV cables would be a second, opt-in catalog of the same
kind, one checked edit per game:
- Monaco: make the comparison at `8C0CED7E` fail, so a TV cable takes the
  game's own mode 1 (60 Hz, step `0x444`). Two bytes.
- Giga Wing: set the flag (for example its initial value) so the game's
  own switch picks mode `0x38`. Its first picture would still be `0x3A`
  until the routine runs; not checked further.

Open points for that decision:
- It is a new behavior in the shared start-up stage that every installed
  reader embeds (the VGA code's place), so it follows
  `docs/global-launch-policy.md`. That is more than a CD music change.
- It only suits 60 Hz-capable sets; a PAL console on a 50 Hz-only
  television would need it off, so it would need a setting or to follow
  the console's own broadcast setting.
- Each game needs its own reviewed edit and a console check; other PAL
  games in the library would each need a study.

## Not established

- Anything on a console beyond the owner's two reports.
- Which other PAL games in the library force 50 Hz on a TV.

## The owner's request, 6 December

"Couldn't we set it up as a selectable list in the settings or something?
Like if it's set to on, it will force NTSC in any PAL game on a regular
cable. It's just a ram patch, I think". A settings entry is outside the
scope AGENTS.md now authorizes (menus and settings excluded except the CD
music option); the owner's word on a spec would extend it. Not designed.
