# usage: sound_real.py AICADRV.BIN OUT   (from the repository root; needs unicorn; the driver is the owner's, read in place)
# sound_trial.py's four cases with the repository's own files in place of its trial copies.
import sys,os,shutil
sys.path.insert(0,os.path.abspath('docs/evidence/cdda-unknown-sound-driver-study')); import sound_trial as t
def copies(tree,out):
    os.makedirs(os.path.join(out,'include/kui'),exist_ok=True)
    shutil.copy(tree+'/src/loader/toy_cdda_output.c',out); shutil.copy(tree+'/src/loader/toy_cdda_player.c',out)
t.copies=copies; sys.exit(t.run('.',sys.argv[1],sys.argv[2]))
