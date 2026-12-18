# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import hashlib
import runpy
import sys

reader, blank = sys.argv[1:]
tool = runpy.run_path(reader)
original = Path(blank).read_bytes()
form = tool['read_file'](original)
assert form['slots'] == 100
assert original == tool['blank_file'](bytes.fromhex(form['id']), 100)
print("PASS supplied blank, 100 slots, SHA256", hashlib.sha256(original).hexdigest())
single = Path('result-0.txt').read_bytes()
for kind in range(8):
    data = Path(f'result-{kind}.txt').read_bytes()
    assert data == single and data[:512] == original[:512] and data[19*512:] == original[19*512:]
    result = tool['read_file'](data)
    assert form['id'] == result['id']
    entries = result['entries']
    assert len(entries) == 100
    assert [e['state'] for e in entries] == [
        'report saved', 'launched, no report saved', 'launched, report cut off',
        'report saved', 'launched, no report saved', 'report saved'] + ['empty']*94
    for index, (product, tag, crc) in enumerate([
            ('T2204M', '1523735084fd', 0x0c19faea), ('T40208N', '1523735084fd', 0xff1143d5),
            ('T15104N', '1ad3ccc4bb61', 0x593bb9e7), ('T15101D-50', '1ad3ccc4bb61', 0xbe13080c),
            ('9D-0800-50', '65376f42d237', 0x4567201c), ('MK-5109505', '65376f42d237', 0x8f9e3f5f)]):
        entry = entries[index]
        launch = entry['launch']
        assert entry['slot'] == index and launch['product'] == product and launch['build'] == tag
        assert 'damaged' not in launch and launch['boot_crc32'] == crc == launch['exec_crc32']
        assert launch['clear_vb'] == 2 and launch['clear_end'] == 0x8ce00000
        if 'report' in entry:
            assert f'TEST SYNTHETIC {product}\n' in entry['report']
print('PASS tool parser in all eight cases, 6 synthetic launches and 94 remaining slots per case.')
