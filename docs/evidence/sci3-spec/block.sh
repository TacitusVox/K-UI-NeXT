# SPDX-License-Identifier: GPL-3.0-only
# Sourced by run.sh: the block profile's builds and comparisons.
# The flags the Standard readers compile the delivered files with (make -n,
# Main fa29279): Virtual VMU On (paced capture, lends its port) and Virtual
# VMU Off (unpaced capture, no loan).
OLD_PACED="-DOLD_DRIVER -DKUI_SCI_SD_TEST=1 -DKUI_RETAIL_TRANSPORT=1 -DKUI_RETAIL_LOW_RESIDENT=1 \
 -DKUI_RETAIL_FAST_IO=1 -DKUI_NATIVE_VMU_ONLY=1 -DKUI_NATIVE_VMU_LITE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 \
 -DKUI_NATIVE_VMU_SCI_RX_PACED=1 -DKUI_SCI_SD_PIO_ONLY=0 -DPACED_CHECK -DLOAN_CHECK"
OLD_PLAIN="-DOLD_DRIVER -DKUI_SCI_SD_TEST=1 -DKUI_RETAIL_TRANSPORT=1 -DKUI_RETAIL_LOW_RESIDENT=1 \
 -DKUI_RETAIL_FAST_IO=1 -DKUI_RETAIL_NATIVE_DISC_CHECK=1 -DKUI_RETAIL_NATIVE_DRIVE_STATE=1"
OLD_BLOCK="$REPO/src/loader/sd_reader.c $REPO/src/loader/retail_sd.c $REPO/src/loader/sci_sd_bus.c"
NEW_PACED="-DSCI3_HOST -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_VMU_SCI_RX_PACED=1 -DPACED_CHECK -DLOAN_CHECK"
NEW_PLAIN="-DSCI3_HOST"
# shellcheck disable=SC2086
build block-old-vmu "$OLD_PACED" $OLD_BLOCK "$HERE/block_check.c"
# shellcheck disable=SC2086
build block-old-off "$OLD_PLAIN" $OLD_BLOCK "$HERE/block_check.c"
build block-new-vmu "$NEW_PACED" "$SKETCH" "$HERE/block_check.c"
build block-new-off "$NEW_PLAIN" "$SKETCH" "$HERE/block_check.c"
build block-new-vmu-retry "$NEW_PACED -DKUI_SCI3_RETRY=1" "$SKETCH" "$HERE/block_check.c"
build block-new-off-retry "$NEW_PLAIN -DKUI_SCI3_RETRY=1" "$SKETCH" "$HERE/block_check.c"
same block-old-vmu block-new-vmu
same block-old-off block-new-off
for v in block-new-vmu block-new-off block-new-vmu-retry block-new-off-retry; do own $v; done
