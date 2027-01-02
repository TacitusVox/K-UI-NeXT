# keys.py "t key t key ..." : key presses by XTEST, t in seconds from now
import sys,time
from Xlib import display,X,XK
from Xlib.ext import xtest
d=display.Display();t0=time.time();a=sys.argv[1].split()
for t,k in zip(a[::2],a[1::2]):
    time.sleep(max(0,float(t)-(time.time()-t0)));[(w.set_input_focus(X.RevertToParent,X.CurrentTime),d.sync()) for w in d.screen().root.query_tree().children if w.get_attributes().map_state==X.IsViewable];c=d.keysym_to_keycode(XK.string_to_keysym(k))
    xtest.fake_input(d,X.KeyPress,c);d.sync();time.sleep(float(__import__("os").environ.get("HOLD",".25")));xtest.fake_input(d,X.KeyRelease,c);d.sync()
