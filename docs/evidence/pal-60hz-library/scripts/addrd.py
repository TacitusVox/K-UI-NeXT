# addrd.py : adds the K-UI reader that starts each disc today to library.tsv (from route.py and K-UI's CD music lists)
import sys;sys.path[:0]=['/tmp/eu','/tmp']
import routes
N={'new':'retail-native-standalone','dual':'retail-native-dual','none':'retail-physical','cd:everyday':'retail-native-cdda','big':'none, over 12 MiB'}
f='/tmp/eu/out/library.tsv';L=[l.rstrip('\n').split('\t') for l in open(f)]
if L[0][-1]!='K-UI reader today':
    L[0].append('K-UI reader today')
    for l in L[1:]:
        r=routes.read(l[0]);l.append(N.get(r) or r.replace('cd:trial_','retail-native-cdda-'))
    open(f,'w').write('\n'.join('\t'.join(l) for l in L)+'\n')
import collections;print(collections.Counter(l[-1] for l in L[1:]))
