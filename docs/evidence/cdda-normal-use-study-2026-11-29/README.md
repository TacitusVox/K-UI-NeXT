# The CD music normal-use study, 29 November 2026

This is what workflow run `wf_e261697d-029` returned, as returned. It was a
host study only: no console ran anything for it. The plan made from it is
`docs/cdda-normal-use-plan.md`. Where that plan and these files differ,
the plan says why.

**How the run was built.** Four reviews ran at once, each followed by an
independent sceptic who checked every claim it made. A plan agent then
wrote from the four as their sceptics had corrected them. Last, a
completeness critic read the plan.

| File | What it holds |
|---|---|
| `weight.md` | What the music service weighs in the Test 90 worker and auxiliary, the room in the installed reader and the other production readers, and the least a lease for music alone would need |
| `heartbeat.md` | What one heartbeat costs, the gaps the ring takes, the games' disc-call rates as the reports bound them, and the other sources a reader sees |
| `reach.md` | The corpus counts recomputed, heap pools, how K-UI routes modules and "CD music: On" today, and what step 5 must preserve |
| `card.md` | What a rebuilt block and a read again are, why Test 90's rose, and what sets the 6.25% floor |
| `plan.md` | The plan agent's draft |
| `critique.md` | The completeness critic's 17 gaps, each with its severity and the fix it asks for |

**Conditions every agent worked under:**
- They read the repository at `67aae330` and the delivered Test 90
  build in `build/m90/` (`e33fec99…4760`), without changing either.
- They wrote only under `build/review7/`, which is not committed.
- They edited and committed nothing, and ran no mutation suite.
- They used no driver bytes beyond host models in the scratchpad.

**What was reproduced.**
- These builds were rebuilt byte for byte by more than one agent with
  the pinned GCC 15.2.0:
  - the installed `f8807cb16561` reader from `e79da8ce` (`09c1480c…`);
  - Test 89 (`8c699161…`);
  - Test 90 (`e33fec99…`).
- The five other production readers at `e79da8ce` were also each
  rebuilt to their installed hash.

**What was not available.** No game executable was on this machine, so
nothing here is original-backed.

Each review labels its own evidence, and the labels are kept apart:
- console reports, as decoded;
- host builds;
- code reading;
- host models;
- inference.
