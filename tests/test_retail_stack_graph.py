#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A partially restored GCC graph cannot silently supply stack evidence."""
from pathlib import Path
import sys
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from check_retail_stack import load,sci3_reader

GRAPH=('graph: { title: "fixture.c"\n'
       'node: { title: "fixture" label: "fixture\\nfixture.c:1:1\\n12 bytes (static)" }\n'
       '}\n')

class CompleteGraph(unittest.TestCase):
    def test_complete_graph(self):
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'fixture.ci';path.write_text(GRAPH)
            self.assertEqual(load([path])[0],{'fixture':12})

    def test_partial_graph_even_after_complete_node(self):
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'fixture.ci';path.write_text(GRAPH.rsplit('\n}',1)[0]+'\n')
            with self.assertRaisesRegex(ValueError,'Truncated compiler callgraph'):
                load([path])

def node(name,source):
    return 'node: { title: "x.o:%s" label: "%s\\n%s:1:1\\n0 bytes (static)" }\n'%(name,name,source)

class Sci3Reader(unittest.TestCase):
    """The stack walk's SCI3 twin applies to a reader with SCI3 alone."""
    def graph(self,*sources):
        folder=tempfile.TemporaryDirectory();self.addCleanup(folder.cleanup)
        path=Path(folder.name)/'reader.ci'
        path.write_text('graph: { title: "x"\n'+''.join(node('f%d'%i,s) for i,s in enumerate(sources))+'}\n')
        return [path]

    def test_old_driver(self):
        self.assertFalse(sci3_reader(self.graph('src/loader/sci_stream.c','src/loader/retail_async.c')))

    def test_sci3(self):
        self.assertTrue(sci3_reader(self.graph('src/experimental/sci3/sci3.c','src/loader/retail_async.c')))

    def test_both_drivers_refused(self):
        with self.assertRaisesRegex(ValueError,'both SD drivers'):
            sci3_reader(self.graph('src/experimental/sci3/sci3.c','src/loader/sci_stream.c'))

if __name__=='__main__':unittest.main()
