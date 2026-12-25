# Plasma Sword (E): host read, 19 December 2026

The evidence for [docs/cdda-plasma-sword-e-read.md](../../cdda-plasma-sword-e-read.md).
It is a host read only. Nothing was built, no source file changed, and
nothing ran on a console. The scripts read the owner's private game file in
place and print addresses, sizes, counts and yes/no only. No game bytes are
stored here beyond a few instruction words that the checks compare against.

## Input

| File | Bytes | CRC-32 | SHA-256 |
|---|---|---|---|
| Plasma Sword (E, T7005D 50) `1ST_READ.BIN`, corpus id 890 | 9,518,936 | F28415D1 | ece7c3532e3e8bf753bb870e1b17ec97c30c5c647832cb94cc4411f4ddfbde11 |

It is the same file the Star Gladiator 2 and Plasma Sword study read
(`docs/cdda-sg2-plasma-study.md`, commit 847986ed, the branch head this
read starts from). `row.py` checks its size and SHA-256 before anything else.

## Scripts

| Script | SHA-256 | What it does |
|---|---|---|
| `sh4.py` | 1c845ce347cd347194cd860c7955049523fbddd29ad2ca96d4b5fc3e0a8688c2 | A small SH-4 disassembler (copied from the study's evidence). |
| `flow.py` | bd5b3486b45f7a19630af2199a2788383ff781928d331f5ef572aab04a48d5bc | A flow walker: every branch inside a function, its calls, its SR writes and literals; and the closure of calls to a depth. |
| `who.py` | ddfe3f471d362b2b02f7624fd8e89854e8cfe631e2d50e6345e6f4891c658500 | The function holding an address, and its callers. Used while reading; no output stored. |
| `between.py` | a7cd4b144f956286eded5f7e64b6e22fbe4806b4d9591d33d011f933a0b4c3aa | The pd 1.09 driver's roles; the pad init's four handlers; the driver exit; spans A, B and C (what runs between the Maple finish and the second start-up's unmask); every chain registration; the routines that call the server. |
| `row.py` | 736877bd5b3935492d3ee4b64eeba33539cdb24c30e9a86127c3180a2479bb49 | The second-start row, checked as `native_start_ok` and the DIRECT32 branch of `native_restart_init_holds` check it, as read and with design M's six edits; the driver's facts across the restart; the vector fill; the sound driver's load. |
| `others.py` | bd531bc1e101e666dab100216eadf5f3eb7c9dbef69bcc59e193eb77895b8873 | Every call of the shut-down and of the start-up, with the calls that follow. |
| `rerun.sh` | 7d3fa260459dedfa3d5d20a4005478569188fa3380f877276c913a24018f9a92 | Reruns all four outputs and compares them with `outputs/`. |

## Outputs

| File | SHA-256 |
|---|---|
| `outputs/between-depth8.txt` | 4fbdf77b36194b99334d4de16a12ae4992f7ec7e52ade907ea46e02a1f63e9dd |
| `outputs/between-depth16.txt` | 58ee1e5eb562de7b4e20e21139b4a9c372c825a33c0922943cff8db27c4032df |
| `outputs/row.txt` | ec6b33317dc4a6d97bc3d0650e7332cae4170c43f29887a8d925fc0da869c86a |
| `outputs/others.txt` | 97b542602abd1386583339dcd2ecbc2d9e9d6645babc44d0111a1d9c5b8c5178 |

Depth 16 gives the same function counts as depth 8 (20, 197 and 41). The
two files differ only in the depth printed.

## Rerun

From the repository root:

    B2_CORPUS=BUNDLE bash docs/evidence/cdda-plasma-sword-e-read-2026-12-19/rerun.sh OUT

It printed "same" for all four outputs on 19 December 2026.

## Limits of the walker

- It does not follow calls through a register it cannot name: 1 in span A
  and 12 in span B (listed in the outputs).
- It walks a BRA within 0x1000 bytes inline, and treats every other BRA as
  a tail call.
- A function is "reached" when any walked instruction is inside it. A
  function that is only named by a data word that no load names would be
  missed. Section 5 of `between.py` looks for such words for the nine
  routines that call the server, and finds none.
