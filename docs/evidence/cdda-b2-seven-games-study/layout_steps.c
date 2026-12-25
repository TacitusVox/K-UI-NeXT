/* SPDX-License-Identifier: GPL-3.0-only */
/* How far the layout proof gets in each program. Prints the driver (family and addresses), whether the two initializer
 * forms, the gun flag and the timers are proved, then for the variable and the uniform pass (every fallback root on) the
 * upper wrapper each proves, the line of src/core/vmu_native_layout.c that refuses last (layout_trace.py), and every
 * literal load of each proved upper wrapper's address with the call through it. Addresses, line numbers and answers only.
 * usage: layout_steps < "ID<TAB>PATH" lines */
#include "layout_traced.c"
#include <stdio.h>
static int last;static uint32_t upper_of,wrapper_of;
bool trace_refusal(int line) {last=line;return false;}
void trace_upper(const char *pass,uint32_t upper,uint32_t wrapper) {(void)pass;upper_of=upper;wrapper_of=wrapper;}
static void callers(const uint8_t *p,size_t n,uint32_t base,uint32_t f) {
    unsigned words=0;
    for(size_t i=0;i+4u<=n;i+=4u) if(phys(u32(p+i))==phys(f)) ++words;
    printf("    words holding %08X: %u; loads:",(unsigned)f,words);
    for(size_t s=0;s+2u<=n;s+=2u) {
        uint16_t c=u16(p+s);unsigned r=(c>>8)&15u;uint32_t v;
        if((c&0xf000u)==0xd000u && literal(p,n,base,s,r,&v) && phys(v)==phys(f)) {
            printf(" %08X into R%u",(unsigned)(base+s),r);
            for(size_t t=s+2u;t<s+40u && t+2u<=n;t+=2u) if(u16(p+t)==(0x400bu|r<<8) || u16(p+t)==(0x402bu|r<<8)) {
                printf(" (%s at %08X)",u16(p+t)&0x20u?"JMP":"JSR",(unsigned)(base+t));break;}
        }
        if((c&0xe000u)==0xa000u) {int32_t d=(int32_t)((c&4095u)^2048u)-2048;
            if(phys(base+(uint32_t)s+4u+(uint32_t)(2*d))==phys(f)) printf(" %s at %08X",c&0x1000u?"BSR":"BRA",(unsigned)(base+s));}
    }
    printf("\n");
}
int main(void) {
    static uint8_t image[16u<<20];char line[4096];
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t');if(!tab) continue;*tab=0;char *path=tab+1;path[strcspn(path,"\n")]=0;
        FILE *f=fopen(path,"rb");if(!f) return 3;
        size_t n=fread(image,1,sizeof(image),f);fclose(f);
        const uint32_t base=UINT32_C(0x8c010000);struct kui_vmu_native_discovery d;memset(&d,0,sizeof d);
        int r=(int)kui_vmu_native_discover(image,n,base,&d);
        printf("%s: driver answer %d family %u submit %08X initializer %08X manager %08X cell %08X lock %08X completion %08X\n",line,r,
            (unsigned)d.family,(unsigned)d.submit,(unsigned)d.initializer,(unsigned)d.manager_initial,(unsigned)d.manager_cell,
            (unsigned)d.lock_cell,(unsigned)d.completion_call);
        if(r!=1) continue;
        struct kui_vmu_native_layout l;uint32_t rule=0,g=0,a=0,b=0;size_t init;
        bool v=at(d.initializer+0x11cu,base,n,0x148u,&init) && variable(image,n,base,init,&d),u=uniform_initializer(image,n,base,&d);
        bool gf=gun(image,n,base,&d,&g),tf=timers(image,n,base,&a,&b);
        printf("  variable initializer %s, uniform initializer %s, gun flag %s %08X, timers %s %08X %08X\n",v?"yes":"no",u?"yes":"no",
            gf?"yes":"no",(unsigned)g,tf?"yes":"no",(unsigned)a,(unsigned)b);
        upper_of=wrapper_of=0;last=0;bool vf=variable_from_bound(image,n,&d,&l,true,true,1u);
        printf("  variable pass: %s, line %d, upper wrapper %08X over wrapper %08X\n",vf?"found":"refused",vf?0:last,(unsigned)upper_of,(unsigned)wrapper_of);
        if(upper_of) callers(image,n,base,upper_of);
        upper_of=wrapper_of=0;last=0;bool uf=uniform_from_bound(image,n,&d,&l,true,true,true,true,0u);
        printf("  uniform pass: %s, line %d, upper wrapper %08X over wrapper %08X\n",uf?"found":"refused",uf?0:last,(unsigned)upper_of,(unsigned)wrapper_of);
        if(upper_of) callers(image,n,base,upper_of);
        bool found=kui_vmu_native_discover_layout_rules(image,n,base,&d,&l,NULL,3u,&rule);
        printf("  with every rule: %s, rule %u\n",found?"found":"refused",(unsigned)rule);
    }
    return 0;
}
