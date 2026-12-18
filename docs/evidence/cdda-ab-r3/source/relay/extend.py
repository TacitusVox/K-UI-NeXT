# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=(p/'relay.py').read_text()
def replace(a,b):
 global s
 assert s.count(a)==1, a
 s=s.replace(a,b)
replace("before=re.sub(", """
before=before[:before.index('                if(gd==1000u')] + Path(__file__).with_name('media.inc').read_text()
before=re.sub(""")
replace("static unsigned cable,pctra,", """static unsigned char *pages[550000];
static unsigned cable,pctra,""")
replace('    memcpy(config,getenv("MODEL_FLASH"),5);','''    unsigned lba0;
    FILE *m=fopen("sectors","rb");
    if(!m)abort();
    while(fread(&lba0,4,1,m)==1){
        if(lba0>=550000 || pages[lba0])abort();
        pages[lba0]=malloc(2048);
        if(fread(pages[lba0],1,2048,m)!=2048)abort();
    }
    fclose(m);
    memcpy(config,getenv("MODEL_FLASH"),5);''')
replace('if(a==0xff80002cu){pctra_reads++;return pctra;}','''if(a==0xffe0001cu)return 0;
    if(a==0xffe00008u)return 0x30;
    if(a==0xffe00004u)return 0;
    if(a==0xff80002cu){pctra_reads++;return pctra;}''')
replace('    put(md,16000000,0,1,0,15999999,0,4,4,45000,45020,len(game),1,1)','    put(md,16000000,0,1,0,15999999,0,8,8,45000,548184,len(game),1,1)')
replace('[(0,300,4),(300,450,0),(45000,200000,4),(200000,500000,0)]','[(0, 6835, 4), (6985, 12935, 0), (45000, 170171, 4), (170321, 184995, 0), (184995, 203307, 0), (203307, 213797, 0), (213797, 216158, 0), (216308, 549150, 4)]')
replace('lo,hi,i+4,1,control','lo,hi,i+8,1,control')
replace('(i+4)*12','(i+8)*12')
replace('stop=1;why="loader refusal";break;',r'''fprintf(stderr,"refused pc %08x PR %08x r4 %08x r5 %08x r6 %08x r7 %08x\n",pc,pr,r[4],r[5],r[6],r[7]);stop=1;why="loader refusal";break;''')
replace("sym={**symbols('resident-sci.elf'),**symbols('stage.elf')}","sym={**symbols('resident-sci.elf'),**symbols('stage.elf')}; sym.update({k:v for k,v in symbols('resident-sci.elf').items() if k in ['_select','_byte','_kui_sci_sd_acquire','_kui_sci_sd_healthy','_kui_sci_sd_release','_kui_sci_stream_take','_kui_sci_stream_fetch']})")
s=s[:s.index("    print('  stop'")]+'''    print('  stop',trace['end'],'pc',trace['pc'],'model steps',trace['steps'],'unknown instructions',trace['unknown'])
    assert trace['end']=='asset' and trace['unknown']==0
    assert 'initial crc 8f9e3f5f' in out.stderr
    assert 'USING VERIFIED NATIVE MAPPING CACHE' in out.stderr
    assert [int(i) for i in re.findall(r'  read ([0-9]+) count',out.stderr)]==[45016,45020,45020,45020,45021,45021,306736]
    assert out.stderr.count("lease hazard 0,0,0 magic 4b4e5031")==7
run("1370","00211",3)
run("1370","00110",3)
run("1370","00110",0)
'''
exec(compile(s,__file__,'exec'))
