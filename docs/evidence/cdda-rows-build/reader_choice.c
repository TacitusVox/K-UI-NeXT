/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's choice of a named reader for a disc (cdda_trial_find, with its own reading of the header),
 * for each IP.BIN given. A dash: no named reader.
 * usage: reader_choice ID IP.BIN ID IP.BIN ... */
#include "kui/game_metadata.h"
/* As in include/kui/runtime.h, which needs the card library. */
struct kui_runtime_info {char build[13];uint32_t payload_bytes,crc32;};
#include <stdio.h>
#include <string.h>
#include TRIALS
int main(int argc,char **argv) {
    for(int a=1;a+1<argc;a+=2) {
        unsigned char ip[256];FILE *f=fopen(argv[a+1],"rb");if(!f || fread(ip,1,256,f)!=256u)return 2;
        fclose(f);struct kui_game_metadata m;if(!kui_game_metadata_ip(ip,&m))return 2;
        const struct cdda_trial *t=cdda_trial_find(&m);
        printf("%s %s %s %s %s %s\n",argv[a],m.product,m.version,m.region,t?t->reader->path+18:"-",t?t->reader->build:"-");
    }
    return 0;
}
