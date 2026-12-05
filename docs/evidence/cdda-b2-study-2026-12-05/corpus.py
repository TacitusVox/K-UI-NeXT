# Study helper (B2): one table of the CD-audio corpus of 20 November 2026 with the plan's group, the driver family
# and the path of each startup program. The programs are the owner's; they are read in place and never copied.
#   B2_CORPUS  the unpacked bundle (the folder that holds library.json and games/)
# The group, driver and track columns come from the plan's own script and the two metadata tables in this repository.
import os, json, importlib.util
HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
def load():
    un = os.environ['B2_CORPUS']
    spec = importlib.util.spec_from_file_location('coverage', os.path.join(REPO, 'docs/evidence/cdda-coverage-plan-2026-12-04/coverage.py'))
    cov = importlib.util.module_from_spec(spec); spec.loader.exec_module(cov)
    lib = json.load(open(os.path.join(un, 'library.json')))
    new = {g['slug']: g for g in lib['games'] if g['status'] == 'bundled'}
    corpus = os.path.join(REPO, 'docs/evidence/cd-audio-corpus-2026-11-20')
    gates = {g['id']: g for g in json.load(open(os.path.join(corpus, 'gates.json')))['games']}
    games = {g['id']: g for g in json.load(open(os.path.join(corpus, 'games.json')))}
    out = {}
    for i in sorted(new):
        out[i] = dict(id=i, group=cov.group(gates[i]), drv=cov.family(games[i]), tracks=cov.tracks(games[i]), title=games[i]['title'],
                      region=games[i]['region'], product=games[i]['product'], boot=new[i]['boot_path'],
                      path=os.path.join(un, 'games', i, *new[i]['boot_path'].split('/')), dir=os.path.join(un, 'games', i))
    return out
