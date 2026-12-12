#!/usr/bin/env python3
# Fingerprint of one source with the Toy test switches off, both modes, as tests/test_toy_test_switches.py computes it.
import hashlib,sys
sys.path.insert(0,'/home/user/K-UI-NeXT/tests')
from toy_test_switches import code_tokens, resolve_toy_switches
text=resolve_toy_switches(open(sys.argv[1]).read())
print('exact',hashlib.sha256(text.encode()).hexdigest())
print('code ',hashlib.sha256('\n'.join(code_tokens(text)).encode()).hexdigest())
