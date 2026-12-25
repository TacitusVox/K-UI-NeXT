# Playing a folder of your own songs

**A** on a song, on the Music page or in the File Manager, plays it. When it
ends, the next song of the same folder plays, and after the last one the
first. This goes on in every other app, until you stop it.

**Which song is next.** Settings > Appearance > Playback decides, as it does
for K-UI's own songs. The top line of the Music page shows the choice, and
**Next** names the song that follows.

| Playback | Folder |
| --- | --- |
| Sequential | by name, as the Music page lists them (`10.ogg` comes before `2.ogg`; write `02.ogg`) |
| Shuffle | every song once in a round |
| Repeat one | the one song again and again |

**Keys.** L and R on Home and in the Disc Ripper play the previous or next
song of the folder. **Y** (Stop) or **X** (Clear cache) on the Music page ends
the folder; L and R then step through K-UI's own songs again. Turning the
volume through Off does not end it. K-UI does not remember the folder when the
console is switched off.

**Which files.** 16-bit WAV and Ogg Vorbis, mono or stereo, up to 6 MiB each.
MP3 is not played. A CD-quality stereo WAV of 6 MiB lasts about 36 seconds, so
whole songs should be Ogg: at 128 kbit/s, 6 MiB is about 6 minutes. A file that
cannot be played is passed over, and the Music page says why. Subfolders are
not played, and K-UI's own songs in `/KUI/apps/music` are left out.

**A short silence between two songs.** Only one of your songs is in memory at
a time, so that the Games list and the previews keep theirs. The next one is
read when the last one has ended, which takes about a second for each MiB. If
a rip, a scan, a transfer or a preview clip is using the card just then, the
song plays once more and the change waits for its next end.

**If the card does not answer,** the song in memory plays on, and K-UI tries
again each time it ends.

Host-checked with `tests/test_music_folder.py`; not yet run on a console.
