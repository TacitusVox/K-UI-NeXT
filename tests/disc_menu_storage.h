/* SPDX-License-Identifier: GPL-3.0-only */
/* Record which connection the GD Play entry points actually use. The
 * fixtures supply the storage and FatFs faults below the session interface. */
#if KUI_SCI2_STORAGE_GUI
#include "storage_session.h"
static struct kui_storage_session *menu_owner;
static unsigned menu_reads,menu_writes;
const char *kui_storage_session_open_media(struct kui_storage_session *card,bool writable) {
    CHECK(card && !menu_owner && !card->connected && !card->sci2);
    if(writable) ++menu_writes;else ++menu_reads;
    if(!kui_sd_connect()) return "session refused";
    card->connected=card->sci2=true;
    menu_owner=card;
    return NULL;
}
const char *kui_storage_session_close(struct kui_storage_session *card) {
    CHECK(card && card==menu_owner && card->connected && card->sci2);
    bool ok=f_mount(NULL,"0:",0)==FR_OK;
    kui_sd_disconnect();
    menu_owner=NULL;
    return ok?NULL:"session release failed";
}
#endif
