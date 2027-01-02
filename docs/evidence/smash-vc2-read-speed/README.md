<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Virtua Cop 2's faster disc reads

For [the note](../../smash-vc2-read-speed.md). Source `9ef58d77`, K-UI `553834ef96b1`.

- Module 83e024d192bfd10fd70363a606f98846bbce0f1e32c9f5500679fa63b9dc52ae, 148784 bytes;
  save helper 5682fde069133ecfa0c215799b4eb29390e24a7e707a0213476d8afd4b929017.
- `VC2_FAST_READS=0`: the delivered module, byte for byte. Swirl's module: byte for byte.
- The 126 compile lines of the two changed files in every recipe's dry run: Virtua Cop 2's two
  differ; 118 read the same after preprocessing, up to brackets; 5 more with the CE event
  service give the same assembly (Smash Pack's menu, Swirl, the earlier probes). One line of the
  menu loader could not be compiled by itself; its module in the ZIP is unchanged.
- K-UI 4,038,404 to 4,038,384 bytes. [Inventory](INVENTORY.json) of
  `KUI-All-Tests-02JAN2027-0227-CST-553834ef96b1.zip`.
- Not run on a console.

## With the ripper fixes: K-UI a62e35df81ee

- `KUI-All-Tests-02JAN2027-0309-CST-a62e35df81ee.zip`, [inventory](INVENTORY-with-ripper.json): K-UI 4,038,384 to
  4,038,800 bytes, no other file changed.
- On the merged code: test-core, test-capture-adapter, test-disc, test-capture-display,
  tests/test_capture_images.py, run_sci2_discovery.sh and run_sci2_ripper.sh pass. The long image
  tests were not finished here; they pass on the ripper's branch by its own account, and the two sides change no common
  source file.
- Not run on a console.
