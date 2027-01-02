# Virtua Cop 2's CD music in Sega Smash Pack

Mike, 1 January 2027: "I want everything working for it" (Sega Smash Pack,
before 3.0), and "Virtua cop 2 is the only game I know of" (that plays audio
tracks). Virtua Cop 2 is a Windows CE game on the disc. It keeps its save card
and its way back to the menu; this adds its music.

Status: built and checked on the PC. Not yet run on the console.

## What the game does

- It asks the drive to play from one place to another (command 21), pauses
  (22), goes on (23) and stops (33). It repeats a track itself: when the time
  of the piece is over, it asks again. A player has to play a request once.
- It sets the disc's volume in the sound chip's two CD inputs
  (`0xa0702040`, `0xa0702044`), in the bits a channel of the chip has.
- Its sound driver never uses channels 46 and 47, and keeps its sounds in a
  heap of 2 MiB, 788 KB of which the largest stage needs.
- Timer 2 runs free at a quarter of the peripheral clock.

## The player

`src/loader/vc2_music/`, 32 KiB at `8cfb8000`, below the save helper. Swirl's
child uses the same 32 KiB for its own purpose, on the console since 2026.

- **Tap.** The 23 words through which the game's CD driver calls the drive
  (`8c0010f0`) name the tap. It notes play, pause, go on and stop, gives the
  card back if the music has it, and goes on to K-UI's disc reader with every
  argument and the return address as they were.
- **Visit.** The controller bridge's word for the save helper's hook names a
  wrapper: before the hook's first phase the card goes back, after its second
  the music works. About sixty visits a second.
- **One visit** checks the blocks that have come in (CRC16), writes them as
  16-bit samples to a ring in the last 64 KiB of sound memory (the heap is
  made 64 KiB smaller), follows the volume, and starts one long DMA reception
  of up to 16 blocks with SCI3's Windows CE form (docs/wince-music-runs.md).
  The music takes 5.7 blocks a visit.
- **The card** is borrowed by the save helper's loan. A visit within a
  millisecond of a call of the game's to the drive leaves it alone.
- **Trouble.** A lost byte: the good blocks before it are kept and the next
  eight receptions run at half speed. A card that is the game's for more than
  0.3 s: silence, then the music goes on from the same note. A sound driver
  that starts anew: the same. A port or bus that does not answer: the music
  ends, the game goes on.

## Loading

The child module carries the code and a blank seed (`include/kui/vc2_music.h`).
K-UI writes the code and a table of the audio tracks and their card runs to
`/KUI/apps/games/smash-vc2-music.bin` and fills the seed. The stage puts the
seed into the reserved bytes of the save helper's launch record. The helper
loads the file's first block before Windows CE starts and checks its CRC; the
code there loads and checks the rest. Then it looks at all 26 words of the kernel image to be changed; if one is not as
expected nothing is changed and the game starts without music.

Older K-UI with this module, and this K-UI with an older module: no music,
nothing else changes.

On the way back to the menu the return loader calls the player's end until it
answers that the card and both channels are free.

## Checks

- `sh tests/run_vc2_music.sh OUT`: the player with the card driver as built,
  on that driver's card model and a model of the two channels; every frame
  played is compared with the disc's.
- `tests/test_vc2_music_start.py`: the module's linked start on the disc's own
  kernel; see docs/evidence/smash-vc2-music/.

## The kernel's check

The save helper checked the 1.8 MB Windows CE kernel twice, byte by byte. It
now does it once, by words (`SMASH_CE_FAST_CHECK`), in Virtua Cop 2 and Swirl:
21 instructions for a byte instead of 124. Estimated 1.2 to 1.9 s per start;
not measured on the console.
