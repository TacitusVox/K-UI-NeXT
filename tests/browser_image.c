/* SPDX-License-Identifier: GPL-3.0-only */
/* Reuse the existing real-FatFs/adapter models, file-handle accounting and
 * FTP client harness. No duplicated socket/card implementation. */
#define main kui_ftp_image_main
#include "ftp_image.c"
#undef main
#include "kui/browser.h"

#if KUI_SCI2_FTP
#include "platform.h"
#include "sci2_gate.h"
#include "kui/music.h"
#include "kui/cd_audio.h"

/* The host replaces only the hardware lease. Both paths use the real
 * gateway, adapter sockets, filesystem and export restrictions. */
static const char *scenario;
static bool leased, unsafe, paused, tried, closed;
static const char *sci2_fault = "";
static bool scenario_is(const char *s) {return scenario && !strcmp(scenario,s);}
#if KUI_SCI2_SPECIAL_GUI
#include "sci2_special_ftp.inc"
#else
unsigned kui_storage_selected(void) {return scenario_is("scif") ? KUI_STORAGE_SCIF : KUI_STORAGE_SCI;}
unsigned kui_storage_active(void) {return scenario_is("other") ? KUI_STORAGE_IDE : kui_storage_selected();}
#endif
bool kui_disc_read_pending(void *ctx) {(void)ctx;return scenario_is("pending");}
bool kui_disc_reset_required(void) {return scenario_is("reset");}
bool kui_cd_audio_owns_drive(void) {return scenario_is("audio");}
void kui_music_status_copy(struct kui_music_status *s) {
    *s=(struct kui_music_status){.playing=!scenario_is("quiet")};
}
void kui_music_pause(void) {
    assert(unsafe && !paused && !leased && !active_bba && !test.connected);
    paused=true;
}
void kui_music_resume(void) {
    assert(0); /* Never restart a song on behalf of a network session. */
}
bool kui_sci2_storage_blocked(void) {return unsafe || leased;}
const char *kui_sci2_failure(void) {return sci2_fault;}
void kui_sci2_reset_failure(void) {
    assert(!kui_sci2_storage_blocked());
    sci2_fault="";
}
#if !KUI_SCI2_SPECIAL_GUI
bool kui_sci2_ftp_open(void) {
    assert(active_bba && !tried && !unsafe && !paused);
    tried=true;
    kui_sd_disconnect(); /* The handoff consumes the connected legacy device. */
    if(scenario_is("refused")) return false;
    leased=true;
    test.active=true;
    kui_media_set(&media);
    return true;
}
bool kui_sci2_capture_close(void) {
    /* No controller or file handle may outlive the BBA storage lease. */
    assert(!active_bba && !test.connected && !test.files && !test.dirs && leased && !closed);
    assert(f_mount(NULL,"0:",0)==FR_OK);
    kui_media_set(NULL);
    test.active=leased=false;
    closed=true;
    if(scenario_is("unsafe")) {
        unsafe=true;
        sci2_fault="DMA release";
    }
    return !*sci2_fault;
}
#endif
#endif

static bool browser_idle_requested;
static uint16_t browser_port;
static bool browser_cancel(void) {
#if KUI_SCI2_FTP && KUI_SCI2_NETWORK_GUI
    if(scenario) return test.stop || (test.ready && !scenario_is("failure"));
#endif
    struct pollfd in={.fd=0,.events=POLLIN};
    if(!test.stop && poll(&in,1,0)>0) {
        char byte;
        if(read(0,&byte,1)<=0 || byte=='s')test.stop=true;
        else if(byte=='b')browser_idle_requested=true;
    }
    /* A test barrier, not a network retry: both finite service sockets must
     * have retired earlier requests, closed their exports and rearmed. */
    if(browser_idle_requested && !test.files && !test.dirs) {
        unsigned count=0;
        if(active_bba) {
            struct kui_net_sockets *net=&active_bba->net;
            for(unsigned i=3;i<=4;i++) {
                uint8_t state=0;
                assert(net->state(net->ctx,i,&state));
                if(state==KUI_NET_LISTEN)++count;
            }
        } else count=test.wifi?wifi_model_listening_count(browser_port):w5500_model_listening_count(browser_port);
        if(count==2u) {
            browser_idle_requested=false;
            printf("BROWSER_IDLE listeners=%u files=%u dirs=%u\n",count,test.files,test.dirs);
        }
    }
    return test.stop;
}
static void browser_publish(const struct kui_browser_status *s) {
    if(s->state == KUI_BROWSER_READY && !test.ready) {
        assert(!test.wifi || wifi_model_listening(s->port));
        /* Even an accidental nested worker dispatch must fail before it
         * touches this service's mounted card or live network adapter. */
        struct kui_ftp_status ftp;
        struct kui_browser_status nested;
        kui_ftp_run(NULL, NULL, &ftp, NULL, NULL, NULL);
        kui_browser_run(NULL, NULL, &nested, NULL, NULL, NULL);
        assert(ftp.state == KUI_FTP_FAILED && nested.state == KUI_BROWSER_FAILED);
        assert(strstr(ftp.message, "current network") && strstr(nested.message, "current network"));
#if KUI_SCI2_FTP && KUI_SCI2_NETWORK_GUI
        assert(leased==(strstr(s->adapter,"+ SCI2")!=NULL));
#if KUI_SCI2_SPECIAL_GUI
        assert(kui_storage_session_owned() && !writer);
        if(leased) assert(disk_status(0)==STA_PROTECT);
#endif
        if(scenario_is("failure")) sci2_fault="read failed";
#endif
        test.ready = true;
        printf("BROWSER_READY port=%u url=%s adapter=%s\n", s->port, s->url, s->adapter);
    }
}
static void browser_seed(void) {
    seed(false);
    assert(kui_sd_connect() && kui_mount(&fs, log_line));
    const char *dirs[] = {"0:/KUI/screenshots", "0:/KUI/reports", "0:/KUI/reports/support",
        "0:/KUI/reports/support/REPORT-000001", "0:/KUI/reports/support/REPORT-000002.part",
        KUI_BROWSER_REPORTS "/hidden", KUI_BROWSER_REPORTS "/system",
        "0:/KUI/exports", "0:/KUI/exports/saves"};
    for(unsigned i=0;i<sizeof(dirs)/sizeof(dirs[0]);++i) assert(f_mkdir(dirs[i]) == FR_OK);
    put("0:/KUI/screenshots/Fish & Chips.bmp", "screen capture\n");
    put("0:/KUI/screenshots/KUI-000002.part", "unfinished screenshot\n");
    put("0:/KUI/reports/support/REPORT-000001/manifest.json", "{\"complete\":true}\n");
    put("0:/KUI/reports/support/REPORT-000002.part/log.txt", "not published\n");
    put(KUI_BROWSER_REPORTS "/hidden/log.txt", "hidden report\n");
    put(KUI_BROWSER_REPORTS "/system/log.txt", "system report\n");
    assert(f_chmod(KUI_BROWSER_REPORTS "/hidden", AM_HID, AM_HID) == FR_OK);
    assert(f_chmod(KUI_BROWSER_REPORTS "/system", AM_SYS, AM_SYS) == FR_OK);
    put(KUI_BROWSER_REPORTS "/private.txtdata", "unsupported report\n");
    put(KUI_BROWSER_REPORTS "/real~1.txt", "literal tilde\n");
    /* Use the actual on-card aliases and check that FatFs can reach both
     * objects through them, independently of the HTTP authorization test. */
    if(fs.fs_type==FS_EXFAT) puts("BROWSER_ALIASES REPORT-000002.part private.txtdata");
    else {
        FILINFO stage, private_file;
        assert(f_stat(KUI_BROWSER_REPORTS "/REPORT-000002.part", &stage) == FR_OK && stage.altname[0]);
        assert(f_stat(KUI_BROWSER_REPORTS "/private.txtdata", &private_file) == FR_OK && private_file.altname[0]);
        char alias[128];
        snprintf(alias, sizeof(alias), KUI_BROWSER_REPORTS "/%s/log.txt", stage.altname);
        assert(f_stat(alias, NULL) == FR_OK);
        snprintf(alias, sizeof(alias), KUI_BROWSER_REPORTS "/%s", private_file.altname);
        assert(f_stat(alias, NULL) == FR_OK && strstr(private_file.altname, ".TXT"));
        printf("BROWSER_ALIASES %s %s\n", stage.altname, private_file.altname);
    }
    put("0:/KUI/exports/saves/Card.vmd", "explicitly exported card\n");
    put("0:/KUI/exports/saves/card.journal", "never shared\n");
    FIL file; UINT wrote;
    assert(f_open(&file, "0:/KUI/screenshots/large.bmp", FA_WRITE|FA_CREATE_NEW) == FR_OK);
    uint8_t bytes[4096];
    for(unsigned i=0;i<sizeof(bytes);++i) bytes[i]=(uint8_t)(i*37u);
    for(unsigned i=0;i<32;++i) assert(f_write(&file,bytes,sizeof(bytes),&wrote)==FR_OK && wrote==sizeof(bytes));
    assert(f_close(&file)==FR_OK);
    assert(f_mount(NULL,"0:",0)==FR_OK);
    kui_sd_disconnect();
}
int main(int argc, char **argv) {
#if KUI_SCI2_SPECIAL_GUI
    scenario=getenv("KUI_TEST_BROWSER_SCI2");
    if(scenario_is("busy"))leased=true;
    if(scenario_is("stop"))test.stop=true;
    if(scenario_is("blocked")) {unsafe=true;sci2_fault="prior fault";}
    browsing=argc>=3 && !strcmp(argv[2],"browser-serve");
    if(!browsing && argc>=3 && !strcmp(argv[2],"serve")) {
        int rc=kui_ftp_image_main(argc,argv);
        assert(!kui_storage_session_owned() && leased==scenario_is("busy") && !test.active);
        if(scenario && !scenario_is("unsafe"))assert(!writer && !test.ready);
        if(!scenario && argc==6 && !strcmp(argv[5],"bba"))
            assert(writer && tried && closed);
        return rc;
    }
#endif
    if(argc < 3 || (strcmp(argv[2], "browser-seed") && strcmp(argv[2], "browser-serve"))) return kui_ftp_image_main(argc, argv);
    setvbuf(stdout, NULL, _IOLBF, 0);
    test.image = fopen(argv[1], "r+b");
    assert(test.image);
    struct stat st; assert(!fstat(fileno(test.image), &st));
    test.blocks = (uint64_t)st.st_size / 512u;
    kui_clock_configure(fixed_clock, NULL, log_line);
    int result=0;
    if(!strcmp(argv[2], "browser-seed")) {
        browser_seed();
#if KUI_SCI2_FTP && KUI_SCI2_NETWORK_GUI
#if KUI_SCI2_SPECIAL_GUI
        puts("BROWSER_NATIVE_ENABLED");
#else
        puts("BROWSER_SCI2_ENABLED");
#endif
#endif
        puts("SEEDED");
    }
    else {
        assert(argc==4 || argc==5);
        bool wifi=argc==5 && !strcmp(argv[4],"wifi");
        bool bba=argc==5 && !strcmp(argv[4],"bba");
        test.wifi=wifi;
#if KUI_SCI2_FTP && KUI_SCI2_NETWORK_GUI
        scenario=getenv("KUI_TEST_BROWSER_SCI2");
        if(scenario_is("blocked")) {unsafe=true;sci2_fault="prior fault";}
#endif
        struct w5500_model_options model={.absent=wifi};
        w5500_model_start(&model);
        struct wifi_model_options board={false,1,0,false,KWM_WIFI_ONLINE};
        if(wifi)wifi_model_start(&board);
        const struct kui_net_ports ports={.w5500=&port,.wifi=wifi?&wifi_model_port:NULL,.bba=bba?&loopback_port:NULL};
        const struct kui_browser_options options={(uint16_t)atoi(argv[3])};
        browser_port=options.port;
        struct kui_browser_status status;
        kui_browser_run(&ports,&options,&status,log_line,browser_cancel,browser_publish);
        printf("BROWSER_STOPPED state=%d requests=%u downloads=%u failures=%u bytes=%llu message=%s\n",
            status.state,status.requests,status.downloads,status.failures,(unsigned long long)status.bytes_out,status.message);
#if KUI_SCI2_FTP && KUI_SCI2_NETWORK_GUI
#if KUI_SCI2_SPECIAL_GUI
        bool busy=scenario_is("busy"), rejected=busy || scenario_is("legacy") || scenario_is("blocked") || scenario_is("reserved") ||
            scenario_is("unselected") || scenario_is("stop") || scenario_is("audio") ||
            scenario_is("reset") || scenario_is("pending");
        bool native=bba && !scenario_is("scif") && !scenario_is("other") && !rejected;
        assert(tried==native && closed==(native && !scenario_is("refused") && !scenario_is("cancel")));
        assert(leased==busy && paused==scenario_is("unsafe") && !kui_storage_session_owned());
        assert(test.ready==(!rejected && !scenario_is("refused") && !scenario_is("cancel")));
        assert(!writer);
#else
        bool eligible=bba && !scenario_is("blocked") && kui_storage_active()==KUI_STORAGE_SCI &&
            kui_storage_selected()==KUI_STORAGE_SCI && !kui_disc_read_pending(NULL) &&
            !kui_disc_reset_required() && !kui_cd_audio_owns_drive();
        assert(tried==eligible && closed==(eligible && !scenario_is("refused")));
        assert(!leased && paused==scenario_is("unsafe"));
        assert(test.ready==(!scenario_is("blocked") && !scenario_is("refused")));
#endif
        assert(!test.writes);
#endif
        if(wifi)wifi_model_stop();
        w5500_model_stop();
        result=status.state==KUI_BROWSER_STOPPED?0:1;
    }
    assert(!active_bba && !test.connected && !test.files && !test.dirs && !fclose(test.image));
    return result;
}
