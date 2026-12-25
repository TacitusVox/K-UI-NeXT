/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/viewport.h"
/* The source column for each output column is x*(width-1)/(inner-1), which
 * depends only on the frame width and inset. Neighbouring output columns
 * mostly take neighbouring source columns, so the rule is kept as runs that
 * move as blocks: 33 of them for a 16-pixel inset. The table is computed once
 * per setting instead of dividing for every pixel of every frame (the SH-4
 * has no hardware divider). Only the drawing thread calls this. A column is
 * left out before each later run, so there are at most width-inner+1 runs
 * and at most inner: never more than 320. */
struct run {uint16_t out,in;};
static struct run runs[321];
static unsigned run_count,run_middle,runs_width,runs_inset;
static void find_runs(unsigned width,unsigned inset) {
    unsigned inner=width-2*inset,count=0,previous=0;
    for(unsigned x=0;x<inner;x++) {
        unsigned in=x*(width-1)/(inner-1);
        if(!x || in!=previous+1) runs[count++]=(struct run){(uint16_t)(inset+x),(uint16_t)in};
        previous=in;
    }
    runs[count].out=(uint16_t)(inset+inner);
    unsigned middle=0;
    while(middle<count && runs[middle].in<runs[middle].out) ++middle;
    run_count=count;run_middle=middle;runs_width=width;runs_inset=inset;
}
static inline void fill(uint16_t *out,unsigned count,uint16_t color) {
    for(;count>=8;count-=8,out+=8)
        out[0]=out[1]=out[2]=out[3]=out[4]=out[5]=out[6]=out[7]=color;
    while(count--) *out++=color;
}
void kui_viewport_inset(uint16_t *pixels,unsigned width,unsigned height,unsigned inset,uint16_t border) {
    if(!pixels || !inset || width>640 || inset>=width/2) return;
    if(width-2*inset<2) return;
    if(runs_width!=width || runs_inset!=inset) find_runs(width,inset);
    /* The left part of a row moves right and the right part moves left. Each
     * run is copied before anything is written over its source by starting in
     * the middle and working outwards; the borders come last. */
    for(uint16_t *row=pixels;height;--height,row+=width) {
        const struct run *run=runs+run_middle;
        uint16_t *out=row+run->out;
        for(unsigned i=run_middle;i;--i) {
            unsigned end=run->out;--run;
            unsigned count=end-run->out;
            const uint16_t *in=row+run->in+count;
            for(unsigned n=count>>2;n;--n,out-=4,in-=4) {
                out[-1]=in[-1];out[-2]=in[-2];out[-3]=in[-3];out[-4]=in[-4];
            }
            if(count&2u) {out[-1]=in[-1];out[-2]=in[-2];out-=2;in-=2;}
            if(count&1u) *--out=in[-1];
        }
        run=runs+run_middle;out=row+run->out;
        for(unsigned i=run_count-run_middle;i;--i) {
            unsigned start=run->out;
            const uint16_t *in=row+run->in;++run;
            unsigned count=run->out-start;
            for(unsigned n=count>>2;n;--n,out+=4,in+=4) {
                out[0]=in[0];out[1]=in[1];out[2]=in[2];out[3]=in[3];
            }
            if(count&2u) {out[0]=in[0];out[1]=in[1];out+=2;in+=2;}
            if(count&1u) *out++=in[0];
        }
        fill(row,inset,border);
        fill(row+width-inset,inset,border);
    }
}
