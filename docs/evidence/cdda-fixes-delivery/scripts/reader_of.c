/* SPDX-License-Identifier: GPL-3.0-only */
/* The reader K-UI picks for a disc with CD music On, as prepare_source does it: the header read by K-UI's own code, the
 * trial table (its size check, then the whole program's CRC-32 and SHA-256), the two small-lease readers by size and
 * CRC-32, the short start and the direct start. Compiled once per tree with that tree's own switches.
 * usage: reader_of < "ID<TAB>IP.BIN<TAB>PROGRAM" lines. IP.BIN holds the 32,768 boot sector bytes. */
#include "kui/game_metadata.h"
#include "kui/hash.h"
#include "kui/core.h"
struct kui_runtime_info {char build[13];uint32_t payload_bytes,crc32;};
#include "kui/native_direct_start.h"
#include "kui/native_exp_lease.h"
#include "kui/native_cart_lease.h"
#ifdef SHORT
#include "kui/native_short_start.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "games_cdda_trials.inc"
static uint8_t *slurp(const char *p,size_t *n) {FILE *f=fopen(p,"rb");if(!f){perror(p);exit(2);}fseek(f,0,SEEK_END);
    *n=(size_t)ftell(f);rewind(f);uint8_t *b=malloc(*n+1);if(fread(b,1,*n,f)!=*n)exit(2);fclose(f);return b;}
static void sha(const uint8_t *p,size_t n,uint8_t out[32]) {struct kui_sha256 s;kui_sha256_init(&s);kui_sha256_update(&s,p,n);kui_sha256_digest(&s,out);}
int main(void) {
    char line[4000];
    while(fgets(line,sizeof(line),stdin)) {
        line[strcspn(line,"\n")]=0;char *a=strchr(line,'\t');*a++=0;char *b=strchr(a,'\t');*b++=0;
        size_t in,n;uint8_t *ip=slurp(a,&in),*p=slurp(b,&n),h[32];struct kui_game_metadata m;
        if(!kui_game_metadata_ip(ip,&m)){printf("%s\theader refused\n",line);continue;}
        /* The disc's file system names the boot file's size; here the file gives it. */
        m.boot_valid=true;m.boot_bytes=(uint32_t)n;
        const uint32_t crc=kui_crc32(0,p,n),ipcrc=kui_crc32(0,ip,in);sha(p,n,h);
        const struct cdda_trial *t=cdda_trial_find(&m);
        const char *reader="everyday";
        char what[200]="";
        const struct kui_native_direct_start *d=kui_native_direct_start_candidate(&m);
        if(d) snprintf(what,sizeof(what),"direct start %s, launcher %s",d->target,kui_native_direct_start_launcher(d,ipcrc,h)?"right":"WRONG");
#ifdef SHORT
        const struct kui_native_short_start *s=kui_native_short_start_candidate(&m,ipcrc);
        if(s) {uint8_t g[32];sha(p,s->program_bytes,g);snprintf(what,sizeof(what),"short start %u, program %s",s->program_bytes,
            kui_native_short_start_program(s,s->program_bytes,g)?"right":"WRONG");}
#endif
        if(t) {reader=t->reader->path+31;
            if(!d) snprintf(what,sizeof(what),"size %s, checksums %s",t->bytes==n?"right":"WRONG",t->crc==crc && !memcmp(t->sha256,h,32)?"right":"WRONG");
            else strcat(what,t->bytes==n?", size right":", size WRONG");}
        else if(kui_native_exp_lease_size((uint32_t)n) && kui_native_exp_lease_program((uint32_t)n,crc))reader="exp";
        else if(kui_native_cart_lease_size((uint32_t)n) && kui_native_cart_lease_program((uint32_t)n,crc))reader="cart";
        printf("%s\t%s %s %s\t%s\t%s\t%s\n",line,m.product,m.version,m.region,reader,t?t->reader->build:"-",what);
        free(ip);free(p);
    }
    return 0;
}
