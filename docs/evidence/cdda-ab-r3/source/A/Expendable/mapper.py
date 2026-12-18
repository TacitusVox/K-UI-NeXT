# SPDX-License-Identifier: GPL-3.0-only
def layout(k,put,store,md,fragment):
    import json,struct,zlib
    info=json.load(open(k+'-info.json'))
    tracks=info['tracks']
    n=len(tracks)
    assert n==28
    boot=next(x for x in info['inventory'] if x['path']=='1ST_READ.BIN')
    assert boot['bytes']==len(open(k+'.bin','rb').read())
    total=n if not fragment else 160-n
    put(md,16000000,0,1,0,15999999,0,n,total,45000,boot['lba'],boot['bytes'],1,1,4,zlib.crc32(open(k+'.bin','rb').read()),zlib.crc32(open(k+'.ip','rb').read()))
    lba=2048
    ix=n
    for i,t in enumerate(tracks):
        lo,hi,control,b=t['start_lba'],t['end_lba'],t['control'],t['sector_bytes']
        assert b==2352 and t['file_bytes']==(hi-lo)*2352
        blocks=((hi-lo)*2352+511)//512
        count=total//n+(i<total%n)
        store(md+252+i*12,struct.pack('<IIHBB',lo,hi,ix,count,control))
        for j in range(count):
            f=j*blocks//count
            length=(j+1)*blocks//count-f
            put(md+252+ix*12,f,lba,length)
            lba+=length+2048
            ix+=1
    assert ix==n+total and lba<16000000
    return ix
