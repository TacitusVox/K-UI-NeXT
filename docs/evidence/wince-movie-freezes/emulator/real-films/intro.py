# intro.py OUT SRC : a disc whose title film's directory entry is the first intro's (place and size), so that the intro plays at once
import sys,os,shutil,subprocess
o,s=sys.argv[1:3]
subprocess.run([sys.executable,'-I','/tmp/disc/mk.py',o,s,'45066','742:91a202000002a2910058dc0202dc5800'],check=True)
