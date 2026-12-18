                if(gd==1000u){stop=1;why="GD limit";break;}
                if(r[7]==0u&&(r[4]==16u||r[4]==17u)){
                    uint32_t dst=VAL(r[5]+8u)&0xffffffu,lba=VAL(r[5])-150u,n=VAL(r[5]+4u);
                    fprintf(stderr,"  read %u count %u dst=%08x lease hazard %u,%u,%u magic %08x\n",lba,n,dst,low,header,foreign,VAL(lease));
                    if(lba>=550000 || n>550000-lba)abort();
                    if(dst<lease+lease_bytes || dst+2048*n>0x1000000u)abort();
                    if(!pages[lba]){stop=1;why="asset";break;}
                }
            }
            if (pc==_kui_sci_sd_acquire || pc==_select || pc==_byte || pc==_kui_sci_sd_release || pc==_kui_sci_sd_healthy){
                r[0]=pc==_kui_sci_sd_healthy ? 1 : pc==_byte ? 255 : 0; t[0]=0;pc=pr;continue;
            }
            if(pc==_kui_sci_stream_take){
                unsigned lba=r[4];
                fprintf(stderr,"  stream block %u\n",r[4]);
                uint32_t area=VAL(_kui_retail_async_region_storage)+0x20u;
                uint32_t base=2048u+(6835u*2352u+511u)/512u+(5950u*2352u+511u)/512u;
                if(lba<base || lba>=base+(125171u*2352u+511u)/512u)abort();
                for(unsigned i=0;i<512;i++){
                    uint32_t at=(lba-base)*512u+i, f=at/2352+45000, j=at%2352;
                    ram[(area&0xffffffu)+i]=j>0&&j<11?255:j==15?1:
                        j>=16&&j<2064&&pages[f]?pages[f][j-16]:0;
                }
                VAL(r[5])=0;r[0]=area;t[0]=0;pc=pr;continue;
            }
            if(pc==_kui_sci_stream_fetch){r[0]=0;t[0]=0;pc=pr;continue;}
            if(p==0x0c001020u && r[7]==0 && r[4]==2){
                VAL(r[5])=0x1c000u;VAL(r[5]+4)=0x4000u;r[0]=0;t[0]=0;pc=pr;continue;
            }
            if(p==0x0c001020u && r[7]==1 && r[4]>=0x1c000 && r[4]<0x20000){
                uint8_t *ptr=ram+(r[5]&0xffffffu);
                if(ptr<ram+0x10000 || ptr+r[6]>ram+0x1000000)abort();
                memset(ptr,0xff,r[6]);
                if(r[4]==0x1c000 && r[6]>=18)memcpy(ptr,"KATANA_FLASH____\x02\x00",18);
                r[0]=0;t[0]=0;pc=pr;continue;
            }
            if(pc==0x8c110d44u || pc==0x8c110e10u || pc==0x8c10c920u)
                fprintf(stderr,"  heap %08x %08x arg %08x %08x free %08x %08x\n",pc,pr,r[4],r[5],VAL(0x8c284c00),VAL(0x8c284c04));
        }
