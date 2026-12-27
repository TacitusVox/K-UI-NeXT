# Boot disc 5: the CD image

What it is: [the plan](../../boot-disc-plan.md), 2.14 (visit 3) and 2.15 (the burn). **Burned and run on the console, 27 December 2026: "V5 bootdisc works great!"** (the owner). No log came back yet, so which steps of
visit 3 ran (the disc check, K-UI without a card, putting it on a spare card) is not known.

| | |
|---|---|
| Sent as | `KUI-Boot-Disc-5-26DEC2026-CST-d13d6d010fee.tar.xz`, 31,430,976 bytes, SHA-256 `a4e788666dfcd45a0e7f9cd17d164c334d70e0362fb99d9930cdb360ee9e9a2c` |
| `KUI-Boot-Disc-5.cdi` | 157,928,585 bytes, SHA-256 `dff5d91df883b64c2b178caf90a905d117fcd76420035a9906c3bd7e5be09cf5` |
| Disc program / Card tools | build `d13d6d010fee`, the bytes that ran on the console from the card on 26 December |
| K-UI on the disc | `5ea69e1572cb`, the newest that has run on the console |
| K-UI folder | 170 files, 53,469,184 bytes packed, in both spacers ([list](pack.json)) |

**The folder** (`folder.py`): the reviewed software of `tools/stage_distribution.py`, that K-UI, and the 26 CD music reader files it takes. Each reader's build, size
and CRC-32 is checked against that K-UI's own rows, and its bytes against the inventories of delivered ZIPs. No game, save or setting is in it.

**Checks, on the PC**
- The disc program, Card tools and the flat program for the CD, built again from `d13d6d010fee`: byte for byte what was delivered.
- The image read back whole; both sessions, the names, the three program copies, every file of both folders by its content; the CD's starter run against it,
  with damage in one, two and three places ([run](verify.txt)).
- The packed file unpacks to the same image.

**Not checked on the PC:** the burn, and everything only a CD can show: the start from cold, the drive's speed on this disc, K-UI without a card.
`image.json` is the builder's own report. The text that goes with the image is [here](image-README.txt).
