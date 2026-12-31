// SPDX-License-Identifier: GPL-3.0-or-later
// Local test fixture. Abort the experiment at the first unexpected sector.
#include <cstdlib>
#include <cstdio>
#include <cstring>
static u32 qvuCrc(const u8 *p) {
    u32 t=~0u;
    for(int i=0;i<2048;i++){
        t^=p[i];
        for(int k=0;k<8;k++) t=(t>>1)^((0u-(t&1u))&0xedb88320u);
    }
    return ~t;
}
static void qvuSector(u32 fad,u32 size,u8 *out){
    if(!std::getenv("QVU_APPLY"))return;
    struct Record {u32 fad,pre,post;u8 block[2048];};
    static Record table[40];
    static bool ready=false; static unsigned count=0;
    static const bool apply=std::getenv("QVU_APPLY")!=nullptr;
    if(!ready){
        FILE *f=std::fopen("local.bin","rb");
        if(!f || std::fseek(f,0,SEEK_END))std::abort();
        auto size=std::ftell(f);
        if(size<=0 || (unsigned long)size>sizeof(table) || size%sizeof(Record))std::abort();
        count=(unsigned)size/sizeof(Record);
        std::rewind(f);
        if(std::fread(table,sizeof(Record),count,f)!=count || std::fgetc(f)!=EOF)std::abort();
        std::fclose(f);
        u32 last=0;
        for(unsigned i=0;i<count;i++){const auto &r=table[i];
            if(r.fad<=last || r.pre==r.post || qvuCrc(r.block)!=r.post)std::abort();
            last=r.fad;
        }
        ready=true;
    }
    for(unsigned i=0;i<count;i++)if(fad==table[i].fad){const auto &r=table[i];
        if(size!=2048 || qvuCrc(out)!=r.pre)std::abort();
        if(apply)std::memcpy(out,r.block,2048);
        const u32 got=qvuCrc(out);
        if(got!=(apply?r.post:r.pre))std::abort();
        std::fprintf(stderr,"QVU %u %08x %08x\n",fad,r.pre,got);
    }
}
