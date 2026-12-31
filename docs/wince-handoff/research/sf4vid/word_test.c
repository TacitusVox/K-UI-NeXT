/* SPDX-License-Identifier: GPL-3.0-only
 * Focused SH-4 bytecode differential harness. Inputs are a verified SURF.EXE
 * and the locally assembled scan.bin. There is no guest data in this file.
 * Model exactly the opcodes reached in the two scanner loops, including delay
 * slots. The original fourth-byte classifier and mask check remain in place.
 * Model them by accepting any code, none, or codes with an odd fourth byte.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifdef NDEBUG
#error Enable assertions for this test
#endif
#include <assert.h>
enum { N=88, CHECK=66, RESET=82 };
typedef unsigned char u8;
typedef uint32_t u32;
typedef uint64_t u64;
typedef struct { unsigned pos, tests; u32 result; u64 instr; } Outcome;
static unsigned align;
static u8 image[2][N];
static u64 totals[2],cases,bytes,tests;
static int accept(unsigned mode,u8 byte) {
    return mode==0?0:mode==1?1:(byte&1);
}
static Outcome reference(const u8 *b,unsigned len,unsigned mode) {
    Outcome o={0};
    while(o.pos+4<=len) {
        if(!b[o.pos]&&!b[o.pos+1]&&b[o.pos+2]==1) {
            o.pos+=4; o.tests++;
            if(accept(mode,b[o.pos-1])) { o.result=o.pos-3; return o; }
        } else o.pos++;
    }
    o.pos=len;return o;
}
static Outcome exec_scan(const u8 *code,const u8 *data,unsigned len,unsigned mode) {
    Outcome o={0};
    if(!len) return o;
    u32 r[16]={0};
    r[10]=len;
    int T=1,delay=-1,pc=0;
    while(pc!=N) {
        if(pc==CHECK) {
            unsigned p=r[8];
            assert(delay==-1 && p>=4 && p<=len && !data[p-4]&&!data[p-3]&&data[p-2]==1);
            assert(r[5]==(u32)(int8_t)data[p-1]);
            o.tests++;
            if(accept(mode,data[p-1])) {o.pos=p;o.result=p-3;return o;}
            pc=RESET;
        }
        assert(pc>=0&&pc<N&&!(pc&1));
        int a=code[pc]+256*code[pc+1],n=(a>>8)&15,m=(a>>4)&15;
        int after=delay;
        delay=-1;
        ++o.instr;
        assert(o.instr<=40ull*len+10);
        if((a>>12)==14)r[n]=(u32)(int8_t)a;
        else if(a==0xc803)T=!((r[0]+align)&3);
        else if(a==0x3086)T=r[8]+4<len;
        else if(a==0x30ac)r[0]+=r[10];
        else if(a==0x78fc)r[8]-=4;
        else if(a==0x8801)T=r[0]==1;
        else if(a==0x6586){
            unsigned at=r[8];assert(at+4<len && ((at+align)&3)==0);
            memcpy(&r[5],data+at,4);r[8]+=4;
        }
        else if(a==0x254c){
            assert(!r[4]);T=0;
            for(int i=0;i<4;i++)T|=!((r[5]>>(8*i))&255);
        }
        else if((a&0xf00f)==0x6003)r[n]=r[m];
        else if((a&0xf00f)==0x6004){assert(r[m]<len);r[n]=(u32)(int8_t)data[r[m]++];}
        else if((a&0xf00f)==0x2008)T=!(r[n]&r[m]);
        else if((a&0xf00f)==0x3000)T=r[n]==r[m];
        else if((a&0xf00f)==0x3006)T=r[n]>r[m];
        else if((a&0xf900)==0x8900) {
            assert(after==-1);
            int target=pc+4+2*(int8_t)a;
            int taken=(a&512)?!T:T;
            if(a&1024)delay=taken?target:pc+4;
            else if(taken){pc=target;continue;}
        }
        else if((a>>12)==10){assert(after==-1);delay=pc+4+2*((a&2047)-(a&2048));}
        else assert(a==9);
        pc=after==-1?pc+2:after;
    }
    assert(delay==-1);o.pos=r[8];return o;
}
static void run(const u8 *data,unsigned n){
    for(align=0;align<4;align++)for(unsigned mode=0;mode<3;mode++) {
        Outcome want=reference(data,n,mode);
        for(int i=0;i<2;i++){
            Outcome o=exec_scan(image[i],data,n,mode);
            assert(o.result==want.result && o.pos==want.pos && o.tests==want.tests);
            totals[i]+=o.instr;
        }
        cases++;
        tests+=want.tests;
        bytes+=want.pos;
    }
}
int main(int argc,char **argv){
    assert(argc==3||argc==5);
    FILE *f=fopen(argv[1],"rb");assert(f && fseek(f,0x961ba,SEEK_SET)==0);
    assert(fread(image[0],1,N,f)==N);fclose(f);
    memcpy(image[1],image[0],N);
    f=fopen(argv[2],"rb");assert(f && fread(image[1],1,66,f)==66 && fgetc(f)==EOF);fclose(f);
    u8 data[4096]={0};
    if(argc==5){
        f=fopen(argv[3],"rb");
        assert(f && fread(image[0],1,46,f)==46 && fgetc(f)==EOF);
        fclose(f);
        f=fopen(argv[4],"rb");assert(f);
        /* Sample packets throughout the source, all four alignments.
           Mask rejects all start codes so the entire chunk is exercised. */
        int chunks=0;
        while(fread(data,1,4096,f)==4096){
            if(chunks++%13) continue;
            for(align=0;align<4;align++) {
                Outcome want=reference(data,4096,0);
                for(int j=0;j<2;j++) {
                    Outcome r=exec_scan(image[j],data,4096,0);
                    assert(r.result==want.result && r.pos==want.pos && r.tests==want.tests);
                    totals[j]+=r.instr;
                }
                bytes+=4096;
            }
        }
        fclose(f);
        printf("bytes=%llu S3=%llu candidate=%llu reduction=%.1f%%\n",
            (unsigned long long)bytes,(unsigned long long)totals[0],(unsigned long long)totals[1],
            100.0*(1.0-(double)totals[1]/totals[0]));
        return 0;
    }
    for(unsigned n=0;n<=9;n++){
        for(unsigned v=0;v<(1u<<(2*n));v++) {
            for(unsigned i=0;i<n;i++)data[i]=((u8[]){0,1,2,255})[(v>>(2*i))&3];
            run(data,n);
        }
    }
    for(unsigned a=0;a<256;a++){
        u8 edge[]={0,0,1,a,0,0,0,1,255-a};
        run(edge,sizeof(edge));
    }
    u32 seed=1977;
    for(int i=0;i<3000;i++){
        for(unsigned j=0;j<sizeof(data);j++){
            seed=seed*1664525u+1013904223u;
            data[j]=(i%2)?(u8)(seed>>24):(u8)(seed>>30);
        }
        run(data,(seed>>20)+1);
    }
    printf("cases=%llu bytes_consumed=%llu classifier_entries=%llu mismatches=0\n",
           (unsigned long long)cases,(unsigned long long)bytes,(unsigned long long)tests);
    printf("synthetic loop instructions stock=%llu candidate=%llu\n",
           (unsigned long long)totals[0],(unsigned long long)totals[1]);
    return 0;
}
