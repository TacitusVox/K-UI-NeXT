# SPDX-License-Identifier: GPL-3.0-or-later
"""Relink Flycast's libretro core with the reader model (kuisim). link.py BUILD DEST HARNESS
HARNESS: the archived test kit's live directory (io.inc puts the tested program edits over the disc's sectors)."""
from pathlib import Path as P
import subprocess as sp,shlex,sys
build,dest,kit=[P(v).resolve() for v in sys.argv[1:4]]
src=P(__file__).resolve().parent
dest.mkdir(exist_ok=True)
commands=sp.check_output(['ninja','-t','commands'],cwd=build,text=True).splitlines()
link,=[shlex.split(x)[2:-2] for x in commands if ' -o flycast_libretro.so ' in x and x.startswith(': && ')]
def sub(t,a,b,n=1):
    assert t.count(a)==n,(t.count(a),a)
    return t.replace(a,b)
jobs=[]
def unit(path,name):
    cmd,=[shlex.split(x) for x in commands if x.endswith('/'+path+'/'+name+'.cpp') and ' -c ' in x]
    return cmd,(build/cmd[-1]).resolve()
def build_one(cmd,source,name,text,replace=True):
    cpp=dest/(name+'.cpp');cpp.write_text(text);obj=dest/(name+'.o')
    jobs.append(sp.Popen(cmd[:cmd.index('-MD')]+['-I'+str(source.parent),'-I'+str(src),'-o',str(obj),'-c',str(cpp)],cwd=build))
    if replace:
        orig=cmd[cmd.index('-o')+1];assert link.count(orig)==1
        link[link.index(orig)]=str(obj)
    else: link.insert(link.index('-o')+2,str(obj))
cmd,s=unit('rec-x64','rec_x64');t=s.read_text()
t=sub(t,'namespace MemSize {','#include "kuisim.h"\nnamespace MemSize {') if t.count('namespace MemSize {')==1 else '#include "kuisim.h"\n'+t
t=sub(t,'\t\tsub(dword[rax], block->guest_cycles);','''\t\tsub(dword[rax], kuiScale(block->vaddr, block->guest_cycles));
\t\tif(const u16 *code=(const u16 *)GetMemPtr(block->addr, block->sh4_code_size)) {
\t\t\tconst int hook=kuiHookFor(block->vaddr, code, block->sh4_code_size);
\t\t\tif(hook>=0) { mov(call_regs[0], hook); GenCall(kuiHook); }\n\t\t\tif(const int re=reHookFor(block->vaddr, code, block->sh4_code_size); re>=0) { mov(call_regs[0], re); GenCall(reHook); }
\t\t\tif(const u32 reads=kuiSoundReads(code, block->sh4_code_size)) { std::fprintf(stderr,"SOUND READ %08x %08x %u\\n",block->vaddr,block->addr,reads); mov(call_regs[0], reads); GenCall(kuiSound); } else if(kuiSoundAt(block->vaddr, code)) { mov(call_regs[0], 1); GenCall(kuiSound); }
\t\t}''')
build_one(cmd,s,'rec_x64',t)
cmd,s=unit('sh4/interpr','sh4_interpreter');t=s.read_text()
t='#include "kuisim.h"\n'+t
t=sub(t,'''		sh4_sched_tick(SH4_TIMESLICE);
	if (Sh4cntx.interrupt_pend)''','''		sh4_sched_tick(SH4_TIMESLICE);
	while (kuiSteal >= SH4_TIMESLICE) {
		kuiSteal -= SH4_TIMESLICE;
		Sh4cntx.sh4_sched_next -= SH4_TIMESLICE;
		if (Sh4cntx.sh4_sched_next < 0)
			sh4_sched_tick(SH4_TIMESLICE);
	}
	if (Sh4cntx.interrupt_pend)''')
build_one(cmd,s,'sh4_interpreter',t)
cmd,s=unit('sh4/interpr','sh4_opcodes');t=s.read_text()
t='#include "kuisim.h"\n'+t
t=sub(t,'	while (!UpdateSystem_INTC())//448\n	{','	while (!UpdateSystem_INTC())//448\n	{\n		kuiIdle(SH4_TIMESLICE);')
build_one(cmd,s,'sh4_opcodes',t)
cmd,s=unit('reios','gdrom_hle');t=s.read_text()
t=sub(t,'#include "hw/holly/holly_intc.h"\n','#include "hw/holly/holly_intc.h"\n#include "hw/holly/sb.h"\n')
t=sub(t,'static int getGdromTicks()\n{','''bool kuiMovie(u32 fad);
bool kuiOn();
bool kuiActive();
void kuiNote(u32, u32, u32);
void kuiGdCall(u32 f, u32 a, u32 b);
void kuiGdRet(u32 r, u32 s, u32 n);
int kuiStart(u32 fad, u32 n);
u32 kuiBlock(int *delay);
int kuiSchedId = -1;
// KSIM_TICK: the emulated drive's own answer instead, with which CE's driver sleeps to the next 25 ms tick
static bool kuiTick() { static const bool on = std::getenv("KSIM_TICK") != nullptr; return on; }
static int getGdromTicks()
{''')
# KSIM_DRIVE: the emulated drive's own time for 10 KB, in cycles (a disc read without K-UI)
t=sub(t,'		return 1000000;','		{ static const int v = std::getenv("KSIM_DRIVE") ? std::atoi(std::getenv("KSIM_DRIVE")) : 1000000; return v; }')
t=sub(t,'''	const u32 sect = std::min(gd_hle_state.multi_read_count, 5u);
''','''	u32 sect = std::min(gd_hle_state.multi_read_count, 5u);
	int kuiDelay = -1;
	if (kuiActive() && sect != 0) {
		sect = kuiBlock(&kuiDelay);
		if (sect == 0) return kuiDelay;
		// K-UI wakes the CE drive driver as soon as a read is complete
		if (sect == gd_hle_state.multi_read_count && !kuiTick()) { asic_RaiseInterrupt(holly_GDROM_CMD); kuiNote(SB_IML2EXT, SB_IML4EXT, SB_IML6EXT); }
	}
''')
t=sub(t,'''	gd_hle_state.result[2] = (gd_hle_state.multi_read_total - gd_hle_state.multi_read_count) * 2048;

	return getGdromTicks();''','''	gd_hle_state.result[2] = (gd_hle_state.multi_read_total - gd_hle_state.multi_read_count) * 2048;

	if (kuiDelay >= 0) return kuiDelay;
	return getGdromTicks();''')
t=sub(t,'	sh4_sched_request(schedId, getGdromTicks());\n\n	gd_hle_state.result[2] = 0;','''	kuiSchedId = schedId;
	sh4_sched_request(schedId, kuiMovie(fad) ? kuiStart(fad, nsect) : getGdromTicks());

	gd_hle_state.result[2] = 0;''')
# K-UI answers "waiting for the drive's interrupt" while an ordinary read is pending, so CE's driver does not sleep a tick
t=sub(t,'''	gd_hle_state.result[3] = 0;
}

static void GDROM_HLE_ReadPIO()''','''	gd_hle_state.result[3] = kuiMovie(fad) && !kuiTick() ? GDC_WAIT_IRQ : 0;
}

static void GDROM_HLE_ReadPIO()''')
t=sub(t,'''	if (SYSCALL_GDROM == r[6])		// GDROM SYSCALL
	{''','''	if (SYSCALL_GDROM == r[6])		// GDROM SYSCALL
	{
		if (kuiOn()) asic_CancelInterrupt(holly_GDROM_CMD);
		kuiGdCall(r[7], r[4], r[5]);''')
# what each call returned
t=sub(t,'#define r Sh4cntx.r\n\nvoid gdrom_hle_op()\n{','#define r Sh4cntx.r\n\nstatic void gdrom_hle_op_do();\nvoid gdrom_hle_op()\n{\n\tconst bool gd = r[6] == SYSCALL_GDROM;\n\tgdrom_hle_op_do();\n\tif (gd) kuiGdRet(r[0], gd_hle_state.status, gd_hle_state.result[2]);\n}\nstatic void gdrom_hle_op_do()\n{')
build_one(cmd,s,'gdrom_hle',t)
cmd,s=unit('imgread','common');t=s.read_text()
t=sub(t,'Disc* chd_parse(',(kit/'io.inc').read_text()+'\nDisc* chd_parse(')
t=sub(t,'\t\tdst += fmt;','\t\tqvuSector(FAD,fmt,dst);\n\t\tdst += fmt;')
build_one(cmd,s,'common',t)
cmd,s=unit('sh4/dyna','blockmanager');t=s.read_text()
m='case 0xfffffde7: // GetTickCount'
t=sub(t,m,m+'\n                    if (std::getenv("KUI_REAL_TICK")) { Do_Exception(addr, Sh4Ex_AddressErrorRead); break; }')
build_one(cmd,s,'blockmanager','#include <cstdlib>\n'+t)
cmd,s=unit('maple','maple_if');t=s.read_text()
t='extern bool ttHeld,ttDead;extern unsigned ttMine,ttGame;\n'+t
t=sub(t,"""		if (SB_MDEN & 1)
		{
			SB_MDST = 1;""","""		const bool mine = SB_MDSTAR >= 0x0c009000 && SB_MDSTAR < 0x0c00d000;
		if (ttDead && !mine) return;
		++(mine ? ttMine : ttGame);
		if (SB_MDEN & 1)
		{
			SB_MDST = 1;""")
t=sub(t,"				SB_MDST = 1;\n				maple_DoDma();","				if (ttDead) return;\n				++ttGame;\n				SB_MDST = 1;\n				maple_DoDma();")
t=sub(t,"			memcpy(p, pair.second.data(), size);","			memcpy(p, pair.second.data(), size);\n			if (ttHeld && size >= 16 && (p[0] & 255) == 8 && p[1] == 0x01000000) p[2] = 0xfffff9f9;")
build_one(cmd,s,'maple_if',t)
cmd,s=unit('sh4/interpr','sh4_interpreter')
build_one(cmd,s,'kuisim',(src/'kuisim.cpp').read_text(),False)
assert all(j.wait()==0 for j in jobs),'compile failed'
link[link.index('-o')+1]=str(dest/'flycast_libretro.so')
sp.run([x for x in link if not x.startswith('-Wl,--dependency-file=')],cwd=build,check=True)
