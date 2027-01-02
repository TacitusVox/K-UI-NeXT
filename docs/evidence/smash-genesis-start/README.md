# Genesis start of Sega Smash Pack: numbers from the console

Source: Mike's `smash-native-phases.txt`, 1 January 2027, Sonic, module set
`cc81e63ca4d2` (the start before the revamp). Milliseconds.

| Part | ms |
|---|---:|
| First engine callback to after GINXFER | 5829 |
| Capsule gate | 25 |
| Capsule from the card (about 270 KB, 632 KB/s) | 427 |
| Proof | 61 |
| Prefix verification | 1701 |
| Card start | 10 |
| Allocation epoch | 3 |
| Recovery, first image | 252 |
| Checkpoint | 13 |
| Image, final identity | 252 |
| Emulator restore | 72 |
| Base relay proof | 253 |
| Library and allocator proof | 1263 |
| Hooks | 5 |
| Emulator start-up, allocator | 903 |
| Worker allocation | 28 |
| Arm | 7 |
| Total | 11418 |

Child to worker: 5073 ms. Not in the file: the time before the emulator's
first byte, and the game's own file.
