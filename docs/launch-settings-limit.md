# Launch settings for more than 128 games

1 January 2027. Host checked, and it works on the console ([result](#console-result-1-january-2027)).

## What was wrong

K-UI kept the launch options of at most 128 games. With the list full it
refused a new game's choices ("Not saved. These choices apply until you leave
this image."), so its CD music choice was back at the default the next time.
Games already in the list could still be changed.

## Why the number was not simply raised

An older K-UI refuses a settings file with more than 128 games. The two files
are written in turn, so after two saves both would be refused. That K-UI would
then show defaults for every game, and its own next two saves would replace
both files. Going back to an older K-UI would lose every choice.

## What it does now

The two files every K-UI knows stay as they are and never hold more than 128
games. Further games go to more pairs of files of the same format, 128 games
each, beside them in `KUI/apps/games`:

| Games | Files |
| --- | --- |
| 1 to 128 | `launch-settings-a.bin`, `launch-settings-b.bin` |
| 129 to 256 | `launch-settings-2-a.bin`, `launch-settings-2-b.bin` |
| up to 2,048 | and so on to `launch-settings-16-a.bin`, `-b.bin` |

A library scan accepts 2,000 games, so every one of them can have its own
choices. Nothing is converted: the existing files are read as before.

- **Saving** changes one pair only: the one that has the game, or the first
  one with room. The checks around a save (the other file untouched, reread
  and compared) are the same for every pair.
- **An older K-UI** reads and changes its 128 games and does not see or touch
  the further files. Games past 128 show their defaults there, as they do
  today. A K-UI with this change then finds both.
- **Memory** is unchanged: one pair is held at a time.
- **Card reads**: with fewer than 128 saved games nothing more is read. For a
  game past the first 128 the files before its own are read first: in the
  image test, 111 sectors for a game in the second pair and about 140 in the
  third, against 55 in the first.
- **Updates** already treat these names as user data, and the installers back
  up `launch-settings-*.bin`.

Limits that remain: the search ends at the first pair with room, so if the
first pair is lost (both files damaged or deleted) the later choices are not
found until it holds 128 games again. Display names and content identity, and
favourites and recent games, have their own limits of 128, which this does not
change.

## Checks

- `build/test-game-launch-settings-file`: 127, 128 and 129 games, all 2,048
  and one more, the first pair byte for byte unchanged when another is
  written, and ten kinds of write failure on a further pair. The case that
  expected the 129th game to be refused now expects it in the second pair.
- K-UI `3a1d5ff7043f`'s own settings code and this one, in turn on the same
  FAT32 and exFAT images: 128 games saved by the old code, its refusal of the
  129th, 172 more saved by the new code, changes by each, and every choice
  found again. This was a one-time check, not a test in the repo.
- `tests/test_update_shared_paths.py` and `tests/test_games_covers_images.py`
  pass.

## The test K-UI

`7f392b79d4da` is K-UI `3a1d5ff7043f` with the change of `bc0688c5`
cherry-picked and nothing else. That commit is on no branch; project files
have it as `launch-settings-limit/source-7f392b79d4da.bundle`, beside
`KUI-Settings-Limit-01JAN2027-1441-CST-7f392b79d4da.zip` (SHA-256
`d64c51a5...d2ce7b0`).

- Size: 4,144,540 bytes, against 4,144,584 for the delivered `3a1d5ff7043f`.
  Built in the same folder the two differ by 40 bytes.
- Two builds, one of them from an empty build folder, give the same file.
- Of all functions in K-UI only those of the settings store changed size.
- `3a1d5ff7043f` rebuilt here is not byte-identical to the delivered file.
  KallistiOS puts its build date and folder in its banner; the shorter folder
  name moves what follows by 4 bytes, and all but two of the 782 differing
  words outside the banner are addresses moved by 4. Those two were not
  traced.
- `tools/check_gui_lines.py` with the full history: every line is contained
  except Main's late-reread fix (7 commits). They change reader sources, a
  delivered reader and its record, and no file K-UI is built from.
- `docs/gui-lines.json` still names `3a1d5ff7043f` as installed on
  this branch. K-UI `14a69ce948c1` of pack step B carries this change too and
  is recorded on `claude/project-thread-cm51px`.

The console check, whichever K-UI carries it: open a game whose choices were
not kept, change an option and see "Saved for this image."; power off and on,
and the choice is still there. The files `launch-settings*.bin` of
`KUI/apps/games` come back, with `launch-settings-2-a.bin` among them. No
control: host checks cover the games already in the list.

`docs/evidence/launch-settings-limit/` has the packager and README text.

## Console result, 1 January 2027

Read by the pack-disc thread from the files the owner brought back, with
K-UI's own decoder (`docs/pack-quake3-background-spec.md`, 18.6, on
`claude/project-thread-cm51px`):

| File | Sequence | Games |
| --- | --- | --- |
| `launch-settings-a.bin` | 375 | 128 |
| `launch-settings-b.bin` | 376 | 128 |
| `launch-settings-2-a.bin` | 1 | 1: Resident Evil 2 disc 1, Background loading and CD music On |
| `launch-settings-2-b.bin` | 2 | 2: the same, and Quake III with both Off |

The first pair did not grow. The second save found the first one's game and
kept it, so the further pair is written and read back on the console. The
launches were two of Resident Evil 2 on `7f392b79d4da`, then Quake III on
`14a69ce948c1`. The owner did not report looking at a kept choice in the
menu after a power cycle.
