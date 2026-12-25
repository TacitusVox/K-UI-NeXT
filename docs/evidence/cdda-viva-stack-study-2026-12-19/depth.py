# SPDX-License-Identifier: GPL-3.0-only
"""Stack depth over Viva's call graph (written by whole.py and vcalls.py).

Usage: python3 -I depth.py graph.json vcalls.json OUT.txt

Three graphs, each a superset of the one before:
  A  direct calls only (bsr; jsr/jmp/bsrf/braf through a literal);
  B  A + the GD file system's two calls through its driver table's read
     entry (8C033516, 8C033600 -> 8C03D662, the table at 8C046920 slot 1);
  C  B + every C++ virtual call resolved by vtable slot (vcalls.py), which
     ignores the object's type and so over-approximates.
Other indirect calls stay open in all three; they are counted.

D(f) is the deepest the stack goes below f's entry. A cycle of calls
(recursion) is not unrolled: its members are listed and the depth is
computed with the cycle's back edges cut, so D is then a lower bound.
Writes addresses, offsets and counts only."""
import json
import sys

sys.setrecursionlimit(1000000)

GD_READ = "8c03d662"
DRIVER_READ_SITES = ("8c033516", "8c033600")


def build(g, v, level):
    edges = {e: [] for e in g}
    for e, f in g.items():
        for p, o, t in f["calls"] + f["tails"]:
            if t in g:
                edges[e].append((p, -o, t))
        if level >= 2:
            for p, o, r, h in f["icalls"]:
                if p in DRIVER_READ_SITES:
                    edges[e].append((p, -o, GD_READ))
        if level >= 3:
            for p, o, r, h in f["icalls"]:
                s = v["sites"].get(p)
                if s and s["kind"] == "virtual":
                    for t in s["targets"]:
                        if t in g:
                            edges[e].append((p, -o, t))
    return edges


def sccs(nodes, edges):
    index, low, on, stack, comps = {}, {}, set(), [], []
    n = [0]
    for root in nodes:
        if root in index:
            continue
        it = [(root, iter([t for _, _, t in edges[root]]))]
        index[root] = low[root] = n[0]
        n[0] += 1
        stack.append(root)
        on.add(root)
        while it:
            x, ch = it[-1]
            adv = False
            for w in ch:
                if w not in index:
                    index[w] = low[w] = n[0]
                    n[0] += 1
                    stack.append(w)
                    on.add(w)
                    it.append((w, iter([t for _, _, t in edges[w]])))
                    adv = True
                    break
                elif w in on:
                    low[x] = min(low[x], index[w])
            if adv:
                continue
            it.pop()
            if it:
                low[it[-1][0]] = min(low[it[-1][0]], low[x])
            if low[x] == index[x]:
                comp = []
                while True:
                    w = stack.pop()
                    on.discard(w)
                    comp.append(w)
                    if w == x:
                        break
                comps.append(comp)
    return comps


def analyse(g, edges, out, name, targets):
    comps = sccs(list(g), edges)
    comp_of = {}
    for i, c in enumerate(comps):
        for x in c:
            comp_of[x] = i
    cyc = [sorted(c) for c in comps
           if len(c) > 1 or any(t == c[0] for _, _, t in edges[c[0]])]
    memo = {}

    def D(f):
        # iterative post-order over the condensation
        if f in memo:
            return memo[f]
        stack = [f]
        while stack:
            x = stack[-1]
            if x in memo:
                stack.pop()
                continue
            pending = [t for _, _, t in edges[x] if comp_of[t] != comp_of[x] and t not in memo]
            if pending:
                stack.extend(pending)
                continue
            best = -g[x]["min_off"]
            for _, w, t in edges[x]:
                if comp_of[t] != comp_of[x]:
                    best = max(best, w + memo[t])
            # members of a cycle: take the best exit over the whole cycle
            memo[x] = best
            stack.pop()
        return memo[f]

    def path(f):
        steps = []
        seen = set()
        while f not in seen:
            seen.add(f)
            best, nxt = -g[f]["min_off"], None
            for p, w, t in edges[f]:
                if comp_of[t] != comp_of[f] and w + D(t) > best:
                    best, nxt = w + D(t), (p, w, t)
            if nxt is None:
                break
            steps.append(nxt)
            f = nxt[2]
        return steps

    root = "8c010000"
    w = out.write
    w("== graph %s\n" % name)
    w("edges %d; cycles %d (functions in cycles %d)\n"
      % (sum(len(x) for x in edges.values()), len(cyc), sum(len(c) for c in cyc)))
    big = [c for c in cyc if len(c) > 1]
    w("largest cycle: %d functions\n" % (max((len(c) for c in cyc), default=0)))
    w("D(entry %s) = %d bytes%s\n" % (root, D(root), " (cycles cut: lower bound)" if cyc else ""))
    w("deepest path from the entry:\n")
    depth = 0
    for p, wgt, t in path(root):
        depth += wgt
        w("  %s +%-6d -> %s own %-6d entry depth %d\n" % (p, wgt, t, -g[t]["min_off"], depth))
    for t in targets:
        # deepest stack at t's entry over paths from the program entry
        memo2 = {}

        def R(f, t=t):
            if f == t:
                return 0
            if f in memo2:
                return memo2[f]
            memo2[f] = None
            stack = [f]
            order = []
            # simple DFS with cycle cut
            best = None
            for p, wgt, c in edges[f]:
                if comp_of[c] == comp_of[f] and c != t:
                    continue
                r = R(c)
                if r is not None and (best is None or wgt + r > best):
                    best = wgt + r
            memo2[f] = best
            return best
        r = R(root)
        w("target %s (own frame %d): deepest entry depth from the program entry: %s\n"
          % (t, -g[t]["min_off"], r))
        if r is not None:
            f = root
            depth = 0
            while f != t:
                best = None
                for p, wgt, c in edges[f]:
                    if comp_of[c] == comp_of[f] and c != t:
                        continue
                    rc = 0 if c == t else memo2.get(c)
                    if rc is not None and (best is None or wgt + rc > best[0]):
                        best = (wgt + rc, p, wgt, c)
                depth += best[2]
                w("  %s +%-6d -> %s own %-6d entry depth %d\n" % (best[1], best[2], best[3], -g[best[3]]["min_off"], depth))
                f = best[3]
    return cyc, D


BIG = ["8c0ae880", "8c0509a0", "8c0a5ca0", "8c06f9c0", "8c080da0", "8c0bb5e0", "8c07ae60"]
STREAM_READ_SITES = ("8c0de1c6", "8c0de1de", "8c0de1f4", "8c0de20e")
PAGE_ENTRY_DEPTH = 0x8C00F400 - 0x8C0071E0  # 8C03D662's entry: SP 8C0071C0 + its 32-byte frame


def extras(g, v, edges, D, out):
    """Graph B only: the deepest subtrees, what lies below the big frames,
    the deepest unresolved indirect calls below them, and the page check."""
    w = out.write
    comps = sccs(list(g), edges)
    comp_of = {x: i for i, c in enumerate(comps) for x in c}
    vtarget = set()
    for s in v["sites"].values():
        if s["kind"] == "virtual":
            vtarget.update(s["targets"])
    w("-- graph B: the 15 deepest direct subtrees (D below the function's entry)\n")
    top = sorted(g, key=lambda f: -D(f))[:15]
    for f in top:
        w("  %s D %-6d own %-6d address-taken %s virtual target %s\n"
          % (f, D(f), -g[f]["min_off"], g[f]["taken"], f in vtarget))

    def outward(f):
        return [(p, wgt, t) for p, wgt, t in edges[f] if comp_of[t] != comp_of[f]]

    def longest_from(root):
        # longest path from root's entry to each reachable function's entry,
        # over the condensation (edges inside a cycle are cut)
        order, seen, stack = [], set(), [(root, False)]
        while stack:
            x, done = stack.pop()
            if done:
                order.append(x)
                continue
            if x in seen:
                continue
            seen.add(x)
            stack.append((x, True))
            for _, _, t in outward(x):
                if t not in seen:
                    stack.append((t, False))
        E = {root: 0}
        for x in reversed(order):
            if x not in E:
                continue
            for _, wgt, t in outward(x):
                if E[x] + wgt > E.get(t, -1):
                    E[t] = E[x] + wgt
        return E

    for t in BIG:
        w("-- below %s (own %d): D %d; deepest direct path\n" % (t, -g[t]["min_off"], D(t)))
        f, depth = t, 0
        while True:
            nxt = max(outward(f), key=lambda e: e[1] + D(e[2]), default=None)
            if nxt is None or nxt[1] + D(nxt[2]) <= -g[f]["min_off"]:
                break
            depth += nxt[1]
            w("    %s +%-6d -> %s own %-6d entry depth %d\n"
              % (nxt[0], nxt[1], nxt[2], -g[nxt[2]]["min_off"], depth))
            f = nxt[2]
        E = longest_from(t)
        sites = []
        for f, e in E.items():
            for p, o, r, h in g[f]["icalls"]:
                if p in DRIVER_READ_SITES:
                    continue
                s = v["sites"].get(p, {})
                sites.append((e - o, p, f, s.get("kind"), s.get("slot")))
        sites.sort(reverse=True)
        w("   unresolved indirect calls below it: %d; the deepest six (stack at the call):\n" % len(sites))
        for d, p, f, k, sl in sites[:6]:
            w("    %s in %s at %d (%s%s)\n" % (p, f, d, k, "" if sl is None else ", slot %d" % sl))

    memo = {}

    def R(f):
        # deepest entry depth of the GD read routine below f's entry, or None
        if f == GD_READ:
            return 0
        if f in memo:
            return memo[f]
        memo[f] = None
        best = None
        for _, wgt, t in outward(f):
            r = R(t)
            if r is not None and (best is None or wgt + r > best):
                best = wgt + r
        memo[f] = best
        return best

    E = longest_from("8c0509a0")
    w("-- the page check: the stream reads in 8c0de1a0 below 8c0509a0\n")
    w("   8c03d662's entry depth on the page: %d\n" % PAGE_ENTRY_DEPTH)
    for p in STREAM_READ_SITES:
        s = v["sites"][p]
        at = E.get(s["func"], 0) - s["off"]
        rs = sorted((R(t), t) for t in s["targets"] if t in g and R(t) is not None)
        w("   %s slot %s: stack at the call %d below 8c0509a0's entry; targets reaching the GD read: %s\n"
          % (p, s["slot"], at, " ".join("%s(R %d, 8c0509a0 entry at %d)" % (t, r, PAGE_ENTRY_DEPTH - at - r)
                                       for r, t in rs) or "none"))
    w("-- interrupt side\n")
    for f in ("8c036834", "8c0318c0"):
        if f in g:
            w("   %s own %d clean %s\n" % (f, -g[f]["min_off"], g[f]["clean"]))


def main():
    g = json.load(open(sys.argv[1]))
    v = json.load(open(sys.argv[2]))
    out = open(sys.argv[3], "w")
    clean = {e for e, f in g.items() if f["clean"]}
    out.write("functions analysed %d; clean %d\n" % (len(g), len(clean)))
    n_ind = sum(len(f["icalls"]) for f in g.values() if f["clean"])
    out.write("indirect call sites in clean functions %d; by kind %s\n" % (n_ind, v["kinds"]))
    targets = [GD_READ, "8c06f9c0", "8c0509a0", "8c0a5ca0", "8c080da0", "8c0bb5e0", "8c07ae60"]
    for level, name in ((1, "A direct"), (2, "B direct + GD driver read"), (3, "C B + virtual by slot")):
        edges = build(g, v, level)
        cyc, D = analyse(g, edges, out, name, targets)
        if level == 2:
            extras(g, v, edges, D, out)
        if level in (1, 3):
            out.write("cycles in %s (first 13, by size):\n" % name[0])
            for c in sorted(cyc, key=len, reverse=True)[:13]:
                own = max(-g[x]["min_off"] for x in c)
                out.write("  %d functions, largest own frame %d: %s%s\n"
                          % (len(c), own, " ".join(c[:6]), " ..." if len(c) > 6 else ""))
    out.close()


if __name__ == "__main__":
    main()
