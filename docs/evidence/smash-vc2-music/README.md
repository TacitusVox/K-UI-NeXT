<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Virtua Cop 2's CD music

For [the spec](../../smash-vc2-music-spec.md). Delivered with the Genesis start
([ZIP and files](../smash-genesis-start/README.md)). Not run on a console yet.

- Module `7742280f651af5b9ae3139f84295de3d2dbe6fef3145e21144beedaa675dc632`, 148,784 bytes,
  save helper of `687e542b`.
- `sh tests/run_vc2_music.sh OUT`: 80 games, 256,659,330 checks, 83,323,694
  frames equal to the disc's, 771 starts, 53,594 card receptions of which 9,174
  slow.
- `tests/test_vc2_music_start.py`: all 26 words of the kernel are as expected
  and are changed; the music's code starts from the linked module.
- K-UI's preparation with the delivered module writes `smash-vc2-music.bin` and
  fills its seed (`tests/test_smash_collection_end_to_end.py FOLDER`).
