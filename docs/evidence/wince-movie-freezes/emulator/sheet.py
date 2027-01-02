# sheet.py RUN [every] : contact sheet of a run's pictures
import sys,glob
from PIL import Image
r=sys.argv[1];k=int(sys.argv[2]) if len(sys.argv)>2 else 1
fs=sorted(glob.glob('/tmp/re2sim/runs/%s/out-*.ppm'%r))[::k]
ims=[Image.open(f).convert('RGB').resize((213,160)) for f in fs];w=6;h=(len(ims)+w-1)//w
s=Image.new('RGB',(213*w,160*h))
for i,m in enumerate(ims): s.paste(m,(213*(i%w),160*(i//w)))
s.save('/tmp/re2sim/runs/%s/sheet.png'%r);print(len(fs),[f[-9:-4] for f in fs])
