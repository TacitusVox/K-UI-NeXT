# real.py : the stage's search and the controller's change over three discs' real file lists and programs (host)
import json,glob,struct,sys,subprocess,os
os.chdir('/tmp/real');R='/home/user/K-UI-NeXT'
F=["-std=gnu11","-O1","-g","-w","-DKUI_RETAIL_CE=1","-DKUI_ARMADA_CE_PROGRAM_CHANGE=1","-DKUI_ARMADA_CE_TV60=1","-I"+R+"/include","-I"+R+"/src/loader","-I"+R+"/src"]
C=[R+"/src/core/retail_image.c",R+"/src/core/data.c"]
subprocess.run(["cc",*F,"-DPROGRAM_STAGE=1","-DKUI_RETAIL_EXTENDED_MAP=1","real.c",*C,"-o","stage"],check=True)
subprocess.run(["cc",*F,"-DKUI_RETAIL_ASYNC=1","-DKUI_ARMADA_CE_STREAM=1","-DKUI_ARMADA_CE_STREAM_TRANSPORT_TEST=1","real.c",*C,R+"/src/core/retail_cursor.c","-o","reader"],check=True)
sys.path.insert(0,'/root/w/t')
from pe import Pe
def go(name,folder,disc,exe,want):
    j=json.load(open(folder+'/startup-info.json'));d=[t for t in j['tracks'] if t['control']&4 and t['number']>1];a,b=d[0],d[-1]
    f=[disc+'/track%02d.iso'%t['number'] for t in(a,b)]
    args=[f[0],str(a['start_lba']),str(a['end_lba']),f[1],str(b['start_lba']),str(b['end_lba'])]
    print('==',name);r=subprocess.run(['./stage','seed',*args],capture_output=True,text=True);print(r.stdout.strip(),r.stderr[-200:])
    r=subprocess.run(['./reader','seed','out'],capture_output=True,text=True);print(r.stdout.strip(),r.stderr[-200:])
    seed=open('seed','rb').read();out=open('out','rb').read();n=struct.unpack_from('<I',seed,8)[0]
    e=[x for x in j['inventory'] if x['path'].strip('/').upper()==exe][0];g=glob.glob(folder+'/'+exe.replace('/','_'))[0]
    o=open(g,'rb').read();x=bytearray(o);p=Pe(g);card=5000+((a['end_lba']-a['start_lba'])*2352+511)//512+333
    for i in range(n):
        lba,at=struct.unpack_from('<IH',seed,20+8*i);off=(lba-card)*512;blk=out[512*i:512*i+512]
        for k in range(512):
            s,q=divmod(off+k,2352)
            if 16<=q<2064:
                z=(s+b['start_lba']-e['lba'])*2048+q-16
                if 0<=z<len(o) and blk[k]!=o[z]: x[z]=blk[k]
    w=bytearray(o)
    for v in want:
        va,h=v.split(':');h=bytes.fromhex(h);q=p.off(int(va,16));w[q:q+len(h)]=h
    print('   bytes that differ',sum(1 for y,z in zip(o,x) if y!=z),'; the same program as in the emulator:',bytes(w)==bytes(x))
P='/root/w/pal/';D='/root/w/emu/disc/'
go('Super Runabout',glob.glob(P+'SUPER_R*')[0],D+'sr0','SUPERRA.EXE',['3e006:00e2','3e008:241f'])
go('The Next Tetris',glob.glob(P+'THE_N*')[0],D+'nt0','TETRISDC.EXE',['5a738:00e2','5a73a:241f','5b894:00e1','5b896:141f'])
go('KISS',glob.glob(P+'KISS*')[0],D+'kstub','APPLICATIONS/CLIENTDC.EXE',['759ea:00e2','759e2:00e1'])
go('Railroad Tycoon II',glob.glob(P+'RAIL*')[0],glob.glob(D+'x_RAIL*')[0],'RT2DC.EXE',['47642:00e3','47646:00e2'])
go('Championship Surfer V1.002',glob.glob(P+'CHAMP*50_V1.002')[0],glob.glob(D+'x_CHAMP*50_V1.002')[0],'SURF.EXE',['4687e:0800','4689c:0800'])
go('Championship Surfer V1.000',glob.glob(P+'CHAMP*D_V1.000')[0],glob.glob(D+'x_CHAMP*D_V1.000')[0],'SURF.EXE',['462c6:0800','462e4:0800'])
go('Urban Chaos',glob.glob(P+'URB*')[0],glob.glob(D+'x_URB*')[0],'FALLENDC.EXE',['c3526:1800'])
