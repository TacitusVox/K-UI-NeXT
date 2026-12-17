/* SPDX-License-Identifier: GPL-3.0-only */
#include "platform.h"
#include "storage_session.h"
#if KUI_SCI2_STORAGE_GUI
#include "sci2_gate.h"
#include "sci2_session.h"
#include "kui/cd_audio.h"
#include "kui/music.h"
#if KUI_SCI2_NATIVE_GUI
#include "sci2_native.h"
#include "sci_audit.h"
#endif

/* Do not let a nested job disconnect or unmount the current owner's card. */
static struct kui_storage_session *owner;
bool kui_storage_session_owned(void) {return owner!=NULL;}

static const char *release(struct kui_storage_session *s, const char *error) {
    bool blocked=kui_sci2_storage_blocked();
    if(blocked) {
        struct kui_music_status music;
        kui_music_status_copy(&music);
        if(music.playing) kui_music_pause();
    } else if(s->resume_music) kui_music_resume();
    *s=(struct kui_storage_session){0};
    owner=NULL;
    if(error && *kui_sci2_failure()) error=kui_sci2_failure();
    if(error || blocked) kui_log("Storage release: %s",error?error:"halted");
    if(blocked) return "Storage halted. Power off before using the card.";
    return error;
}

static const char *refuse(const char *reason) {
    kui_log("Storage refused: %s",reason);
    return reason;
}

static const char *open_device(struct kui_storage_session *s, bool writable, enum kui_sci2_volume_mode mode) {
    if(!s || owner) return refuse("Storage already in use");
    if(kui_sci2_storage_blocked()) return refuse("Storage unavailable. Check Diagnostics.");
    kui_sci2_reset_failure();
#if KUI_SCI2_NATIVE_GUI
    enum kui_sci_route route=kui_sci_native_route();
    if(route==KUI_SCI_ROUTE_REFUSED) return refuse("Storage busy or unavailable");
    owner=s;
    *s=(struct kui_storage_session){.connected=true};
    if(route==KUI_SCI_ROUTE_CONNECTED) return NULL;
#else
    if(!kui_sd_connect()) return refuse("SD card unavailable");
    owner=s;
    *s=(struct kui_storage_session){.connected=true};
    /* Explicit cross-device bench rows must keep their requested link. */
    unsigned link=kui_storage_active();
    const char *reason=kui_storage_selected()!=KUI_STORAGE_SCI?"selected transport":
        link!=KUI_STORAGE_SCI?"explicit transport":kui_cd_audio_owns_drive()?"CD audio":
        kui_disc_reset_required()?"drive reset":kui_disc_read_pending(NULL)?"pending disc read":NULL;
    if(reason) {
        kui_log("Storage: %s retained (%s)",link==KUI_STORAGE_SCI?"legacy SCI":
            link==KUI_STORAGE_SCIF?"SCIF":link==KUI_STORAGE_IDE?"IDE/CF":"other",reason);
        return NULL;
    }

#endif
    if(mode==KUI_VOLUME_BENCHMARK) {
        struct kui_music_status music;
        kui_music_status_copy(&music);
        s->resume_music=music.playing;
        if(s->resume_music) kui_music_pause();
    }
#if KUI_SCI2_NATIVE_GUI
    const char *problem=kui_sci2_native_open(writable,mode);
    if(problem) {
        kui_sd_set_params(KUI_STORAGE_AUTO,true);
        return release(s,problem);
    }
    s->sci2=kui_sci2_active(); /* AUTO may have found IDE after no SD. */
#else
    /* The gate consumes the original connection even on failure. Never
     * retry a refused handoff or an ambiguous write on the other driver. */
    if(!kui_sci2_local_open(writable,mode))
        return release(s,kui_cancelled()?"Stopped":"SCI2 storage check failed");
    s->sci2=true;
#endif
    return NULL;
}

const char *kui_storage_session_open(struct kui_storage_session *s, bool writable) {
    return open_device(s,writable,KUI_VOLUME_LOCAL);
}

const char *kui_storage_session_open_benchmark(struct kui_storage_session *s) {
    return open_device(s,true,KUI_VOLUME_BENCHMARK);
}

const char *kui_storage_session_open_media(struct kui_storage_session *s, bool writable) {
    return open_device(s,writable,KUI_VOLUME_MEDIA);
}

const char *kui_storage_session_open_report(struct kui_storage_session *s) {
    return open_device(s,true,KUI_VOLUME_SCAN_REPORT);
}

#if KUI_SCI2_SPECIAL_GUI
const char *kui_storage_session_check(struct kui_storage_session *s,uint32_t *crc) {
    if(!s || !crc || owner || kui_storage_selected()!=KUI_STORAGE_SCI)
        return refuse("SCI2 card check unavailable");
    if(kui_cancelled()) return "Stopped";
    kui_sd_set_params(KUI_STORAGE_SCI,true);
    const char *problem=open_device(s,false,KUI_VOLUME_CHECK);
    if(problem) {
        kui_sd_set_params(KUI_STORAGE_AUTO,true);
        return problem;
    }
    if(!s->sci2) {
        problem=kui_storage_session_close(s);
        return problem?problem:"SCI2 required for card check";
    }
    *crc=kui_sci2_native_crc();
    return NULL;
}

static const char *transition(struct kui_storage_session *s,bool writable,
                             enum kui_sci2_volume_mode mode,const uint64_t *before) {
    if(!s || owner!=s || !s->sci2) return refuse("No native storage owner");
    const char *problem=before?kui_sci2_native_retry_read(*before):kui_sci2_native_reopen(writable,mode);
    if(!problem) return NULL;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    return release(s,problem);
}

const char *kui_storage_session_reopen(struct kui_storage_session *s,bool writable) {
    return transition(s,writable,KUI_VOLUME_CAPTURE,NULL);
}
const char *kui_storage_session_reopen_bounded(struct kui_storage_session *s) {
    return transition(s,false,KUI_VOLUME_BOUNDED,NULL);
}
const char *kui_storage_session_reopen_report(struct kui_storage_session *s) {
    return transition(s,true,KUI_VOLUME_SCAN_REPORT,NULL);
}
const char *kui_storage_session_retry_read(struct kui_storage_session *s,uint64_t before) {
    return transition(s,true,KUI_VOLUME_MEDIA,&before);
}
#endif

const char *kui_storage_session_finish_test(struct kui_storage_session *s) {
    if(!s || owner!=s) return "Storage test has no card";
#if KUI_SCI2_NATIVE_GUI
    if(s->sci2) {
        const char *problem=kui_sci2_native_finish_test();
        if(problem) {
            kui_sd_set_params(KUI_STORAGE_AUTO,true);
            return release(s,problem);
        }
    }
#else
    if(s->sci2 && !kui_sci2_local_finish())
        return release(s,"SCI2 test release or history check failed");
#endif
    return NULL;
}

const char *kui_storage_session_close(struct kui_storage_session *s) {
    if(!s || owner!=s) return NULL;
    if(s->sci2) {
#if KUI_SCI2_NATIVE_GUI
        const char *problem=kui_sci2_native_close();
        kui_sd_set_params(KUI_STORAGE_AUTO,true);
        return release(s,problem);
#else
        return release(s,kui_sci2_capture_close()?NULL:"SCI2 storage release failed");
#endif
    }
    bool ok=f_mount(NULL,"0:",0)==FR_OK;
    kui_sd_disconnect();
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    return release(s,ok?NULL:"Cannot release SD filesystem");
}
#endif
