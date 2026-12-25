/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's own track mapper (src/apps/games_retail.c) on a real 128 KiB-cluster exFAT image: a disc of 66 files, three of
 * them data, the third in N pieces and the others in one, as Plasma Sword (US) lies on the owner's card (N = 132,
 * docs/cdda-all-tests-19dec.md). Prints, for a CD music reader of 160 and of 224 slots, whether K-UI's map holds every
 * file, and what K-UI says if not (the text is trial.patch's). The files' bytes are made; only the number of tracks and
 * pieces is the disc's. Built by rerun.sh with the helpers of tests/test_native_track_capacity.c.
 * usage: map_slots WORK-IMAGE */
#include "capacity-helpers.inc" /* that test, its main renamed */

static void disc_on_card(const char *path,unsigned tracks,unsigned pieces,FATFS *fs,struct kui_game_image *game) {
    image=fopen(path,"w+b");assert(image);
    assert(!fseek(image,SECTORS*512L-1,SEEK_SET) && fputc(0,image)==0);
    static uint8_t work[8192];MKFS_PARM format={.fmt=FM_EXFAT|FM_SFD,.n_fat=1,.align=1,.au_size=cluster_bytes};
    assert(f_mkfs("0:",&format,work,sizeof(work))==FR_OK);
    assert(f_mount(fs,"0:",1)==FR_OK && fs->csize==cluster_bytes/512);
    *game=(struct kui_game_image){.count=tracks};uint32_t lba=0;
    for(unsigned i=0;i<tracks;++i) {
        struct kui_game_image_track *t=&game->tracks[i];
        snprintf(t->name,sizeof(t->name),"T%02u.bin",i+1);
        if(i==2)lba=45000;
        t->start_lba=lba;t->control=(i==0 || i==2 || i==tracks-1)?4:0;t->sector_bytes=2352u;
        const uint32_t sectors=i==2?((pieces-1u)*cluster_bytes)/2352u+2u:11u;
        t->end_lba=lba+=sectors;t->file_bytes=sectors*2352u;
        FIL file,spacer;assert(f_open(&file,t->name,FA_CREATE_NEW|FA_WRITE)==FR_OK);
        if(i==2)assert(f_open(&spacer,"separate.bin",FA_CREATE_NEW|FA_WRITE)==FR_OK);
        write_track(&file,i+1,2352u,(uint32_t)t->file_bytes,i==2?&spacer:NULL);
        if(i==2)assert(f_close(&spacer)==FR_OK);
        assert(f_close(&file)==FR_OK);
    }
}
int main(int argc,char **argv) {
    assert(argc==2);
    static const unsigned counts[]={132,94,93,30,29,1},readers[]={160,224};
    puts("K-UI's map for a disc of 66 tracks (3 data, 63 audio), track 3 in N pieces, every other file in one");
    for(unsigned c=0;c<sizeof(counts)/sizeof(counts[0]);++c) {
        FATFS fs;struct kui_game_image game;
        disc_on_card(argv[1],66,counts[c],&fs,&game);
        struct files files={.root="/"};struct kui_volume vol={.count=SECTORS};
        for(unsigned r=0;r<2;++r) {
            disc.track_count=66;bool audio=false;
            const enum map_result result=map_tracks(&files,&fs,&vol,&game,&disc,readers[r],&audio);
            const unsigned used=disc.track_count+disc.extent_count;
            printf("N %3u, reader of %u slots: ",counts[c],readers[r]);
            if(result==MAP_OK && audio)printf("starts, %u slots used\n",used);
            else printf("%s; K-UI says: %s\n",result==MAP_OK?"holds the data files only":"does not hold the data files",
                background_map_refusal("CD music reader",readers[r],true,&files,&fs,&vol,&game,&disc,log_map));
        }
        assert(f_mount(NULL,"0:",0)==FR_OK && !fclose(image));
    }
    return 0;
}
