<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The three lag fixes on the console, 2 January 2027, K-UI dc86edb9afec

| Game | The owner | The card's reports |
| --- | --- | --- |
| Hydro Thunder (Europe) | "No more bars on hydro thunder loading screens" | Slot 57: reader ht `e3efc81f3c45`, program `55E9B520`; 0 underruns |
| Vigilante 8: Second Battle (J), CD music On | "still felt like it had gummy controls, which I assume is pretty bad input lag" | Slot 58: reader v8 `fb162ddcb7d8`, payload CRC `841A9047`, program `6F076661`; 2 underruns; music 1.14 ms a refresh, as before |
| Panzer Front (J) | "I don't think Panzer tank had any CD music but I was playing the game" | Pack New reader `e721601c9dd6`, CD music off |

- **Hydro Thunder and Panzer Front: fixed** on this console.
- **Vigilante 8: the right reader and program, and still gummy.** No report says that the two values were written; only the boot
  screen's `MEMORY FIT:` line does, and the owner did not mention it. What is left is explained in
  [the lag study](../../../lag-study-2027-01-02.md), "What is left after the queue".
- The owner did not say how the picture looks in Hydro Thunder's race, or whether one press counts once in Second Battle.
