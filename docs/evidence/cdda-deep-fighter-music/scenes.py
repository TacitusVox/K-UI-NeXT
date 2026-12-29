"""Runs the US program's own music routines (music_routines.py) through menu and game-over sequences.
python3 -I scenes.py 1ST_READ.BIN music_routines.py   (the program is the owner's and is not kept here)"""
import sys; exec(open(sys.argv[2]).read())
def case(name,f):
    print('==',name); g=Game(); g.run(2); g.slider(80); g.run(6); g.leave(); g.run(2); g.over(); g.run(5); f(g); print('   end:',g.S(),'| playing:',g.st==1,'level',g.vol)
def one(g): g.pause(); g.run(1); g.allstop(); g.run(2); g.slider(70); g.run(20)
def two(g): one(g); g.slider(60); g.run(8)
def play(g): g.pause(); g.run(1); g.allstop(); g.run(2); [(g.slider(70-i%2),g.run(1.5+i%3)) for i in range(12)]
def fresh(g): g.allstop(); g.run(2); g.slider(70); g.run(5)
def nxt(g): g.pause(); g.run(1); g.allstop(); g.run(2); g.mission(12); g.run(5)
for n,f in (('no pause, one move',fresh),('paused, then stopped; one move, wait 20 s',one),('same, second move 20 s later',two),('same, twelve moves 1.5 to 3.5 s apart',play),('same, then mission music (track 12)',nxt)): case(n,f)
