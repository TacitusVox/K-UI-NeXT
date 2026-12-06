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
   console's language setting into `8C30881C` (corrected 6 December: the
   word's readers branch on 1, 2, 4 and 5 and pick per-language files; it
   is not a TV setting);
3. immediately stores 1 (English) into `8C30881C`, over that result;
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
  game's own mode 1 (60 Hz, step `0x444`). Corrected 6 December: that
  alone is not enough. The display start-up (`8C10CE4C`) and the intro
  movie (`8C1061C0`) also follow the forced region letter, so the spec has
  three edits.
- Giga Wing: corrected 6 December: the spec changes the start-up's mode
  `0x3A` to the game's own `0x38`. The game then skips its 50/60 question
  and sets the flag itself.

The spec: [pal-60hz-tv-catalog.md](pal-60hz-tv-catalog.md).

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

Later the same day the owner relayed ChatGPT's suggestion of per-game
fixes applied automatically on a TV cable, and called it "a good point".
The spec follows it: [pal-60hz-tv-catalog.md](pal-60hz-tv-catalog.md).
It needs no menu entry.

## The general route (outline only, not designed for build)

Researched on 6 December before the owner's per-game decision. Recorded
so it need not be found again [program]:
- **The shared library.** Monaco and Giga Wing contain the same SDK
  display library: the same instructions, apart from literal addresses.
  - Its start-up mode set is at Monaco `8C193FB2` and Giga Wing `8C11D1A2`.
  - Its mode change is at Monaco `8C194270` and Giga Wing `8C11D460`.
- **The mode code.** The library takes a mode code:
  - bits 0–1: 0 NTSC, 1 VGA, 2 PAL;
  - `0x10`: 640 wide;
  - `0x20`: 480 high.
  Both games use `0x38` for 60 Hz on a TV. Monaco uses `0x7A` and Giga
  Wing `0x3A` for 50 Hz. The meaning of bits `0x08` and `0x40` is not
  established.
- **The cable checks.** A VGA request (1) takes its own branch, which sets
  640×480 and VGA output and never reads the cable. Every other request
  reads the cable (Monaco `8C117864`, Giga Wing `8C0B5F60`) and sets the
  output from it: 2 gives `0x200`, 3 gives `0x300`, 1 gives `0x100`,
  anything else `0x300`.
- **The idea.** Tell the game that a VGA cable is connected, so it takes
  its own 60 Hz timing. Turn the library's VGA request into `0x38`, and
  leave the library's own cable read untouched.
- **Open points:**
  - Monaco's outer start-up (`8C110020`) keeps its own copy of the mode and
    calls `8C195B4C` (the mode's two low bits) and `8C195BDC` (the mode)
    again after the mode set. Giga Wing's outer layer is different code.
    The translation would have to reach all of these.
  - Games that refuse VGA would need their VGA catalog entry first.
    Caesars Palace 2000 has no known fix
    ([community index](evidence/automatic-vga/expanded/community-index.md)).
  - Coverage beyond this one library version is unknown.
