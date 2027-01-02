#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The launcher's streamed Maple witness is the discovery's own.

K-UI cannot hold a program larger than its free memory (under 8 MiB on the
console), so for such a program it searches the stream for the witness of the
SDK check's first step (src/apps/games_native_witness.inc) and refuses the
combined Background module where there is none. That is sound only while the
launcher's table and bounds are exactly the discovery's
(src/core/vmu_native_discovery.c) and that step is still what every stage's
check starts with. This test reads the sources and fails when either moves:
a new Maple family, another table or other bounds need the launcher's search
changed in the same commit.
"""
import hashlib
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PAIR = re.compile(r"\{\s*(-?\d+)\s*,\s*0x([0-9a-fA-F]{4})\s*\}")

# The code the launcher's refusal rests on, pinned whole: (file, from this text,
# through this text, SHA-256). The statements checked one by one below say what
# matters in it; these pins catch what they cannot name, such as a second way
# to accept a driver, a check skipped in some mode, or a longer program.
#
# A pin that fails means that code changed. Before updating it, answer for the
# change: can a combined module's stage now start a program that has no even
# site, from 0x53c to its last 0x1b8 bytes, at which the 32 words of `words`
# match? If it can (a new Maple family, a mode that skips the check, a program
# longer than the boot file), change src/apps/games_native_witness.inc and its
# use in games_native_cache.inc in the same commit, so that the launcher no
# longer refuses such a program; then update the pin.
#
# The indexed loop still visits candidates for words[0] and sdk_at still
# checks every word before all three startup forms. Layout rules still require
# that discovery. The arena and zero-tail proofs can only shorten the file,
# CART can refuse it, and an unseeded relay must still run discovery.
# A+B R3's direct tail (trial A and compact readers only) can also only shorten
# the file, by its six-byte suffix after a replayed record; an unreplayed one
# restores the whole file before discovery, as the zero tail does.
# The merged readers (docs/cdda-r3-merge-spec.md): the Expendable allowlist
# can only refuse a program, and Rush 2049 EU beta's edits run only after its
# whole-file SHA-256 matches and leave discovery as it was.
# C-L kits H and I (docs/cdda-cl-batch1-port.md) act only in finish(), after
# sdk_at has matched: H treats one literal as data in V8 Second Battle J
# alone (size and SHA-256), I moves three SHA-pinned programs from the early
# family to its P2 form. Each can only reclassify or refuse a found driver.
# Viva's top stack (docs/cdda-viva-stack-spec.md 4.1, TOY_VIVA_STACK): after
# the replay, a stage that moved Viva's stack stops unless the replayed record
# is Viva's. It can only refuse a program; discovery is as it was.
# Round B1 (docs/cdda-b1-build-spec.md 4, TOY_B1_ARENA): after the replay, the
# B1 stage stops without a replayed arena record, before any discovery. It
# can only refuse a program; no other stage has the block.
# The two V-Rally places (docs/cdda-v-rally-study.md 7.2, TOY_VRALLY): right
# after that block, the stage stops a program at one of them unless its own
# memory row is the one matched and will apply. It can only refuse a program;
# no other reader has the block.
# Quake III's place (docs/pack-quake3-cdda-spec.md 7.2, TOY_QUAKE3): right
# after that one, the same stop for one more place and its own row. It can
# only refuse a program; no other reader has the block.
# South Park Rally (docs/cdda-south-park-lock.md, KUI_NATIVE_RALLY_LOCK): like
# kit I, it acts only after sdk_at has matched, and names the call sites of one
# program by its size and SHA-256. It can only reclassify a found driver. The
# European disc's row (KUI_NATIVE_RALLY_EUROPE) is one more of the same kind.
PINS = (
    ("the Maple discovery", "src/core/vmu_native_discovery.c", None, None,
     "4e33152b172545a591424e9885dc51c2d8d3d308bd454b46fa79b79b7bf2e64b"),
    ("the program extent", "src/core/vmu_native_program.c", "static size_t arena_tail(", None,
     "2d46a919acae80b3e4fe74209145ce0c16b2d5383b6460185a909fcbe187e719"),
    ("the layout step", "src/core/vmu_native_layout.c", "bool kui_vmu_native_layout_discover(",
     "static bool bind_failure(",
     "23f5ba568654f9134d994ad0055e0a84d5c405b53165af4d02971e82f28f9b7d"),
    ("the stage's check", "src/loader/native_cold_discovery.inc", None, None,
     "699bea267e9570ef9b735c99dbbf5791bd4786da6e5783a1f9385d6dcaa859a5"),
    ("the stage's relay up to its check", "src/loader/vmu_native_heap_probe_stage.c",
     "void kui_retail_stage_relay(const uint32_t *frame,uint32_t ccr) {",
     "native_report(2u,native_heap.initializer_slot);",
     "57990e4931d190823bc01b67bfdc49d3173e51d90d4fcc030d695cd5567faf84"),
)


def pinned(path, begin, end):
    text = (ROOT / path).read_text()
    start = 0
    if begin is not None:
        assert text.count(begin) == 1, f"{path}: {text.count(begin)} places begin with {begin!r}"
        start = text.index(begin)
    stop = len(text)
    if end is not None:
        assert end in text[start:], f"{path}: no {end!r} after {begin!r}"
        stop = text.index(end, start) + len(end)
    return hashlib.sha256(text[start:stop].encode()).hexdigest()


def table(text, declaration):
    found = re.findall(re.escape(declaration) + r"\s*=\s*\{(.*?)\};", text, re.S)
    assert len(found) == 1, f"{declaration}: {len(found)} tables"
    return [(int(offset), int(value, 16)) for offset, value in PAIR.findall(found[0])]


def production_recipes():
    """Account for the K2/S3 host fixture without exempting the root Makefile."""
    recipes = {path.name: path.read_text() for path in sorted(ROOT.glob("Makefile*"))}
    host = recipes["Makefile"].replace("\\\n", " ")
    fixture = "GMCACHE_LIST_FIXTURE_FLAGS"
    declaration, = re.findall(r"^GMCACHE_LIST_FIXTURE_FLAGS := (.*)$", host, re.M)
    expected = (
        "EXIT_RULE_FORMS EXIT_RULES LAYOUT_RULES HEAP_V201 EARLY_SDK EARLY_SDK_DISCOVERY PD107 "
        "PD107_DISCOVERY ZERO_TAIL ZERO_TAIL_ALLOWED HEAP_RESTART_CALL HEAP_RESTART_CALL_ALLOWED "
        "EARLY_P2_FORM2 EARLY_P2_FORM2_ALLOWED LATE_ROUTE LATE_ROUTE_ALLOWED ZERO_TAIL_MARKS "
        "HEAP_RESTART_DIRECT HEAP_RESTART_DIRECT_ALLOWED"
    )
    assert declaration.split() == [f"-DKUI_NATIVE_{name}=1" for name in expected.split()]
    host = host.replace(f"{fixture} := {declaration}", "", 1)
    # The only consumers are five K2 test binaries (the third with group E
    # round 1's entry root, docs/cdda-group-e-round-1-spec.md 4; the fourth
    # and fifth with Looney Tunes round A's D13 and then E2 as well,
    # docs/cdda-looney-tunes-round-a-spec.md 2.2 and 2.3) and S3's test
    # script.
    uses = [line for line in host.splitlines() if fixture in line]
    assert len(uses) == 6 and all(line.startswith("\t") and line.count(fixture) == 1 for line in uses)
    assert all("tests/test_games_native_cache.c" in line for line in uses[:5])
    assert "-DKUI_NATIVE_ENTRY_ROOT=1" not in uses[0] + uses[1]
    assert all("-DKUI_NATIVE_ENTRY_ROOT=1" in line for line in uses[2:5])
    assert "-DKUI_NATIVE_HOOK_ENTRY_ROOT=1" not in uses[0] + uses[1] + uses[2]
    assert all("-DKUI_NATIVE_HOOK_ENTRY_ROOT=1" in line for line in uses[3:5])
    assert "-DKUI_NATIVE_CRT_ZERO_BSS=1" not in "".join(uses[:4]) and "-DKUI_NATIVE_CRT_ZERO_BSS=1" in uses[4]
    assert "tests/run_native_cache_s3.sh" in uses[5]
    assert all(fixture not in body for file, body in recipes.items() if file != "Makefile")
    # The twin start-up row's host test (docs/cdda-early-sdk-leftovers-spec.md
    # 4): its own fixture, used only by test-native-twin-start's two compiles.
    fixture = "TWIN_START_TEST_FLAGS"
    declaration, = re.findall(r"^TWIN_START_TEST_FLAGS := (.*)$", host, re.M)
    expected = (
        "EXIT_RULE_FORMS EXIT_RULES HEAP_V201 EARLY_SDK EARLY_SDK_DISCOVERY PD107 "
        "PD107_DISCOVERY HEAP_RESTART_CALL HEAP_RESTART_DIRECT TWIN_START"
    )
    assert declaration.split() == [f"-DKUI_NATIVE_{name}=1" for name in expected.split()]
    host = host.replace(f"{fixture} := {declaration}", "", 1)
    uses = [line for line in host.splitlines() if fixture in line]
    assert len(uses) == 2 and all(line.startswith("\t") and line.count(fixture) == 1
                                  and "tests/test_vmu_native_twin_start.c" in line for line in uses)
    assert all(fixture not in body for file, body in recipes.items() if file != "Makefile")
    # The Viva stack's host test (docs/cdda-viva-stack-spec.md 4.1): its own
    # fixture, K-UI's exit-rule state with Viva's start row, used only by
    # test-native-viva-stack's two resolution-cache compiles (the second
    # with KUI_NATIVE_VIVA_STACK).
    fixture = "VIVA_STACK_CACHE_FLAGS"
    declaration, = re.findall(r"^VIVA_STACK_CACHE_FLAGS := (.*)$", host, re.M)
    expected = (
        "EXIT_RULE_FORMS EXIT_RULES LAYOUT_RULES HEAP_V201 EARLY_SDK EARLY_SDK_DISCOVERY PD107 "
        "PD107_DISCOVERY PD107_RAM_END ZERO_TAIL HEAP_RESTART_CALL EARLY_P2_FORM2 LATE_ROUTE "
        "DISC_CHECK_PASS HEAP_RESTART_DIRECT ENTRY_ROOT HOOK_ENTRY_ROOT CRT_ZERO_BSS VIVA_START"
    )
    assert declaration.split() == [f"-DKUI_NATIVE_{name}=1" for name in expected.split()]
    host = host.replace(f"{fixture} := {declaration}", "", 1)
    uses = [line for line in host.splitlines() if fixture in line]
    assert len(uses) == 2 and all(line.startswith("\t") and line.count(fixture) == 1
                                  and "tests/test_vmu_native_resolution_cache.c" in line for line in uses)
    assert "-DKUI_NATIVE_VIVA_STACK=1" not in uses[0] and "-DKUI_NATIVE_VIVA_STACK=1" in uses[1]
    assert all(fixture not in body for file, body in recipes.items() if file != "Makefile")
    recipes["Makefile"] = host
    return recipes


def check_zero_tail_store():
    """S3 is confined to two GUI objects. Readers never publish its keys."""
    dc = (ROOT / "Makefile.dc").read_text()
    assert {path.name: re.findall(r"^(.*)-DKUI_NATIVE_ZERO_TAIL_STORE=1", path.read_text(), flags=re.M)
            for path in ROOT.glob("Makefile*") if "-DKUI_NATIVE_ZERO_TAIL_STORE=1" in path.read_text()} == {
        "Makefile.dc": ["$(GUI_ZERO_TAIL_STORE_OBJECTS): CPPFLAGS += "]}
    assert re.findall(r"^GUI_ZERO_TAIL_STORE_OBJECTS := (.*)$", dc, flags=re.M) == [
        "build/dc/src/core/vmu_native_heap.o build/dc/src/apps/games_retail.o"]


def main():
    check_zero_tail_store()
    core = (ROOT / "src/core/vmu_native_discovery.c").read_text()
    gui = (ROOT / "src/apps/games_native_witness.inc").read_text()
    layout = (ROOT / "src/core/vmu_native_layout.c").read_text()
    resolution = (ROOT / "src/core/vmu_native_resolution_cache.c").read_text()
    stage = (ROOT / "src/loader/native_cold_discovery.inc").read_text()
    preflight = (ROOT / "src/apps/games_native_cache.inc").read_text()

    # The discovery's site table is `words`, and the launcher's is the same, in
    # order. Its other three tables belong to startup_p2_at, a later step that
    # accepts no site. The fifth, `form2`, is the second start-up form's
    # (docs/cdda-f1-later-round-1b-spec.md 3.2): it belongs to
    # startup_p2_form2_at, a later step that accepts no site either. A sixth
    # table is a new family.
    assert core.count("struct witness {int16_t offset;uint16_t value;};") == 1
    assert re.findall(r"static const struct witness (\w+)\[\]", core) == \
        ["words", "w", "ordinary", "extended", "form2"], "another witness table: a new family?"
    later = core[core.index("static bool startup_p2_at("):]
    assert all(later.count(f"static const struct witness {name}[]") == 1 for name in ("w", "ordinary", "extended"))
    form2 = core[core.index("static const struct witness form2[]"):]
    assert form2.index("static bool startup_p2_form2_at(") < form2.index("static int startup_p2(") and \
        not re.search(r"\bform2\s*\[", core[:core.index("static const struct witness form2[]")]) and \
        not re.search(r"\bform2\s*\[", core[core.index("static bool sdk_at("):core.index("static bool wrapper_at(")]), \
        "the second start-up form's table is read before its matcher or by sdk_at"
    assert len(re.findall(r"\bwords\s*[\[)]", core)) == 5 and not re.search(r"\bwords\s*[\[)]", later), \
        "the site table is read outside sdk_at"
    words = table(core, "static const struct witness words[]")
    mine = table(gui, "static const struct native_witness_word native_witness_words[]")
    assert len(words) == 32 and words == mine, "the launcher's witness is not the discovery's"

    # sdk_at tests the whole table before anything else, and nothing accepts a site without it.
    body = core[core.index("static bool sdk_at("):core.index("static bool wrapper_at(")]
    first = body.index("if(site<0x53cu || site>n || n-site<0x1b8u || (site&1u)) return false;")
    loop = body.index("for(unsigned i=0;i<sizeof(words)/sizeof(words[0]);i++)\n"
                      "        if(u16(p+site+words[i].offset)!=words[i].value) return false;")
    assert first < loop and "return true" not in body[:loop]
    assert len(re.findall(r"\bsdk_at\(", core)) == 2, "sdk_at has another caller"

    # The discovery's loop: its first site, its last, its step; resolved only through sdk_at.
    discover = core[core.index("const uint8_t *p=image;unsigned found=0,partial=0;"):]
    assert ("KUI_SCAN_FOR(size_t,site,0x53cu,site<n && n-site>=0x1b8u,2u,"
            "KUI_SCAN_9028,p,n,u16(p+site)==0x9028u) {") in discover
    assert words[0] == (0, 0x9028)
    scan = (ROOT / "include/kui/native_scan_index.h").read_text()
    index = (ROOT / "src/core/native_scan_index.c").read_text()
    assert "#define KUI_SCAN_FOR(T,V,INIT,COND,STEP,SET,P,N,TEST) for(T V=INIT;COND;V+=STEP)" in scan
    assert "case 0x9u: m=KUI_SCAN_MOVW|(op==0x9028u?KUI_SCAN_9028:0u); break;" in index
    assert "if(!sdk_at(p,n,base,site,&r)) continue;" in discover
    assert "if(!found) return partial?KUI_VMU_NATIVE_INCOMPLETE:KUI_VMU_NATIVE_NOT_FOUND;" in discover
    assert discover.count("return KUI_VMU_NATIVE_RESOLVED;") == 1

    # The launcher's bounds are those of the loop and the table.
    def number(name):
        value = re.search(r"#define " + name + r" (0x[0-9a-f]+|\d+)u\b", gui)
        assert value, name
        return int(value.group(1), 0)
    assert number("NATIVE_WITNESS_FIRST") == 0x53c and number("NATIVE_WITNESS_TAIL") == 0x1b8
    assert number("NATIVE_WITNESS_BEFORE") == -min(offset for offset, _ in words) == 258
    assert number("NATIVE_WITNESS_AFTER") == max(offset for offset, _ in words) + 2 == 368
    assert number("NATIVE_WITNESS_AFTER") <= number("NATIVE_WITNESS_TAIL")
    assert number("NATIVE_WITNESS_BEFORE") <= number("NATIVE_WITNESS_FIRST")

    recipes = production_recipes()

    def switch_sites(name):
        sites = {}
        for file, body in recipes.items():
            if name not in body:
                continue
            sites[file] = re.findall(r"^(.*)-D" + name + r"=1(?=\s|$)", body, re.M)
            assert len(sites[file]) == len(re.findall("-D" + name + r"\b", body)), (file, name)
        return sites

    # pd 1.09 (docs/cdda-early-sdk-spec.md 3.4): the family-4 discovery is
    # K-UI's record builder alone. It is called only in the builder's
    # discover(), under KUI_NATIVE_EARLY_SDK_DISCOVERY, and no loader's
    # makefile sets that switch; only K-UI's recipe (Makefile.dc) does.
    sources = [path for folder in ("src", "include") for path in sorted((ROOT / folder).rglob("*"))
               if path.is_file() and path.suffix in (".c", ".h", ".inc", ".S")]
    def calls(name, path):
        text = re.sub(r"/\*.*?\*/", "", path.read_text(errors="replace"), flags=re.S)
        return len(re.findall(r"(?<![\w.])" + name + r"\(", text))
    whole = {path.relative_to(ROOT).as_posix(): (calls("kui_vmu_native_discover_layout_pd109", path),
                                                  calls("kui_vmu_native_discover_pd109", path))
             for path in sources}
    whole = {name: count for name, count in whole.items() if count != (0, 0)}
    assert whole == {"include/kui/vmu_native_discovery.h": (0, 1), "include/kui/vmu_native_layout.h": (1, 0),
                     "src/core/vmu_native_discovery_pd109.c": (0, 1), "src/core/vmu_native_layout.c": (1, 1),
                     "src/core/vmu_native_resolution_cache.c": (1, 0)}, whole
    wrapper = layout[layout.index("bool kui_vmu_native_discover_layout_pd109("):]
    wrapper = wrapper[:wrapper.index("\n}\n") + 3]
    assert wrapper.count("kui_vmu_native_discover_pd109(") == 1
    builder = resolution[resolution.index("static bool discover(const void *image,size_t n,uint32_t load,"):]
    builder = builder[:builder.index("enum kui_vmu_native_heap_result heap=")]
    at = builder.index("kui_vmu_native_discover_layout_pd109(")
    guard = builder.rindex("#if KUI_NATIVE_EARLY_SDK_DISCOVERY", 0, at)
    assert "#endif" not in builder[guard:at] and "#else" not in builder[guard:at]
    for path in sorted(ROOT.glob("Makefile*")):
        if path.name not in ("Makefile", "Makefile.dc"):
            assert "KUI_NATIVE_EARLY_SDK_DISCOVERY" not in path.read_text(), path.name
            assert "KUI_NATIVE_SCAN_INDEX" not in path.read_text(), path.name

    # pd 1.07 (docs/cdda-early-sdk-pd107-spec.md 3.6): the family-5
    # discovery and the syMalloc 1.01 scan are K-UI's record builder alone,
    # called only in the builder's discover(), under
    # KUI_NATIVE_PD107_DISCOVERY, and no loader's makefile sets that switch.
    names = ("kui_vmu_native_discover_layout_pd107", "kui_vmu_native_discover_pd107",
             "kui_vmu_native_heap_discover_v101")
    whole = {path.relative_to(ROOT).as_posix(): tuple(calls(name, path) for name in names) for path in sources}
    whole = {name: count for name, count in whole.items() if count != (0, 0, 0)}
    assert whole == {"include/kui/vmu_native_discovery.h": (0, 1, 0), "include/kui/vmu_native_layout.h": (1, 0, 0),
                     "include/kui/vmu_native_heap.h": (0, 0, 1),
                     "src/core/vmu_native_discovery_pd107.c": (0, 1, 0), "src/core/vmu_native_layout.c": (1, 1, 0),
                     "src/core/vmu_native_heap.c": (0, 0, 1),
                     "src/core/vmu_native_resolution_cache.c": (1, 0, 1)}, whole
    wrapper = layout[layout.index("bool kui_vmu_native_discover_layout_pd107("):]
    wrapper = wrapper[:wrapper.index("\n}\n") + 3]
    assert wrapper.count("kui_vmu_native_discover_pd107(") == 1
    builder = resolution[resolution.index("static bool discover(const void *image,size_t n,uint32_t load,"):]
    builder = builder[:builder.index("if(heap==KUI_VMU_NATIVE_HEAP_NONE) {")]
    for name in ("kui_vmu_native_discover_layout_pd107(", "kui_vmu_native_heap_discover_v101("):
        at = builder.index(name)
        guard = builder.rindex("#if KUI_NATIVE_PD107_DISCOVERY", 0, at)
        assert "#endif" not in builder[guard:at] and "#else" not in builder[guard:at]
    for path in sorted(ROOT.glob("Makefile*")):
        if path.name not in ("Makefile", "Makefile.dc"):
            assert "KUI_NATIVE_PD107_DISCOVERY" not in path.read_text(), path.name
    # pd 1.07 round 3 (docs/cdda-early-sdk-pd107-round-3-spec.md 3.4): K-UI's
    # withdraw value for the RAM-end tolerance is set on games_retail.o only,
    # and no other K-UI or loader makefile sets it.
    assert switch_sites("KUI_NATIVE_PD107_RAM_END_ALLOWED") == \
        {"Makefile.dc": ["build/dc/src/apps/games_retail.o: CPPFLAGS += "]}
    # pd 1.07 round 4 (docs/cdda-early-sdk-pd107-round-4-spec.md 3.3):
    # v101_wrapper(), syMalloc 1.01's start-up call through the wrapper
    # form, is in vmu_native_heap.c only, defined and called under
    # KUI_NATIVE_PD107_DISCOVERY.
    whole = {path.relative_to(ROOT).as_posix(): calls("v101_wrapper", path) for path in sources}
    assert {name: count for name, count in whole.items() if count} == {"src/core/vmu_native_heap.c": 2}, whole
    heap = re.sub(r"/\*.*?\*/", "", (ROOT / "src/core/vmu_native_heap.c").read_text(), flags=re.S)
    for at in [match.start() for match in re.finditer(r"v101_wrapper\(", heap)]:
        guard = heap.rindex("#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY", 0, at)
        assert "#endif" not in heap[guard:at] and "#else" not in heap[guard:at]
    # Round 4 (spec 3.5): layout rule D2 for family 5 is one pass in
    # pd107_from_bound(), under KUI_NATIVE_LAYOUT_RULES, through
    # uniform_store_root(), reporting KUI_VMU_NATIVE_LAYOUT_RULE_D2.
    bound = layout[layout.index("static bool pd107_from_bound("):]
    bound = bound[:bound.index("\n}\n") + 3]
    assert bound.count("uniform_store_root(") == 1 and bound.count("KUI_VMU_NATIVE_LAYOUT_RULE_D2") == 1
    at = bound.index("uniform_store_root(")
    guard = bound.rindex("#if KUI_NATIVE_LAYOUT_RULES", 0, at)
    assert "#endif" not in bound[guard:at] and "#else" not in bound[guard:at]
    # pd 2.02 (docs/cdda-cleopatra-study.md 4.4): the family-6 discovery and
    # layout are K-UI's record builder alone, under
    # KUI_NATIVE_PD202_DISCOVERY, asked last; no loader's makefile sets it.
    names = ("kui_vmu_native_discover_layout_pd202", "kui_vmu_native_discover_pd202")
    whole = {path.relative_to(ROOT).as_posix(): tuple(calls(name, path) for name in names) for path in sources}
    assert {name: count for name, count in whole.items() if count != (0, 0)} == {
        "include/kui/vmu_native_discovery.h": (0, 1), "include/kui/vmu_native_layout.h": (1, 0),
        "src/core/vmu_native_discovery_pd202.c": (0, 1), "src/core/vmu_native_layout.c": (1, 1),
        "src/core/vmu_native_resolution_cache.c": (1, 0)}, whole
    at = builder.index("kui_vmu_native_discover_layout_pd202(")
    guard = builder.rindex("#if KUI_NATIVE_PD202_DISCOVERY", 0, at)
    assert "#endif" not in builder[guard:at] and "#else" not in builder[guard:at]
    assert at > builder.index("kui_vmu_native_discover_layout_pd107(")
    assert switch_sites("KUI_NATIVE_PD202_DISCOVERY") == {"Makefile.dc": ["$(GUI_PD202_OBJECTS): CPPFLAGS += "]}
    # Hydro Thunder (US) (docs/cdda-sound-memory-games-study.md 8.5): the row
    # and pd 1.09's second root form are K-UI's record builder alone; no
    # loader's makefile sets the switch.
    assert switch_sites("KUI_NATIVE_HYDRO_US") == {"Makefile.dc": ["$(GUI_HYDRO_US_OBJECTS): CPPFLAGS += "]}
    root = "uniform_r5_root("
    bound = layout[layout.index("static bool pd109_from_bound("):]
    bound = bound[:bound.index("\n}\n") + 3]
    assert bound.count(root) == 1
    guard = bound.rindex("#if defined(KUI_NATIVE_HYDRO_US) && KUI_NATIVE_HYDRO_US", 0, bound.index(root))
    assert "#endif" not in bound[guard:bound.index(root)] and "if(!found)" in bound[guard:bound.index(root)]
    # F-1 later kinds round 1 (docs/cdda-f1-later-round-1-spec.md 3.5): K-UI's
    # withdraw value for the zero-tail rows is set on games_retail.o only; the
    # switch KUI_NATIVE_ZERO_TAIL on K-UI's three objects (the zero-tail check,
    # the rows, the launch check) and in the CD music reader's recipe flag,
    # and in no other makefile.
    assert switch_sites("KUI_NATIVE_ZERO_TAIL_ALLOWED") == \
        {"Makefile.dc": ["build/dc/src/apps/games_retail.o: CPPFLAGS += "]}
    assert switch_sites("KUI_NATIVE_ZERO_TAIL") == \
        {"Makefile.dc": ["$(GUI_ZERO_TAIL_OBJECTS): CPPFLAGS += "],
         "Makefile.vmu-native-toy-suite": ["FLAGS += ", "NATIVE_FLAGS += "]}
    dc = (ROOT / "Makefile.dc").read_text()
    assert re.findall(r"^GUI_ZERO_TAIL_OBJECTS := (.*\n.*)$", dc, flags=re.M) == \
        ["build/dc/src/core/vmu_native_program.o \\\n    build/dc/src/core/vmu_native_heap.o build/dc/src/apps/games_retail.o"]
    toy = (ROOT / "Makefile.vmu-native-toy-suite").read_text()
    flag = toy[toy.index("ifeq ($(TOY_ZERO_TAIL),1)"):]
    assert flag.index("NATIVE_FLAGS += -DKUI_NATIVE_ZERO_TAIL=1") < flag.index("else ifneq ($(TOY_ZERO_TAIL),0)")
    # F-1 later kinds round 2 (docs/cdda-f1-later-round-2-spec.md 3.4): K-UI's
    # withdraw value for the call rows is set on games_retail.o only; the
    # switch KUI_NATIVE_HEAP_RESTART_CALL on K-UI's two objects (the rows and
    # the query, the launch check) and in the CD music reader's recipe flag
    # (its stage and entry), and in no other makefile.
    assert switch_sites("KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED") == \
        {"Makefile.dc": ["build/dc/src/apps/games_retail.o: CPPFLAGS += "]}
    assert switch_sites("KUI_NATIVE_HEAP_RESTART_CALL") == \
        {"Makefile.dc": ["$(GUI_RESTART_CALL_OBJECTS): CPPFLAGS += "],
         "Makefile.vmu-native-toy-suite": ["$(STAGE_OBJ): private FLAGS += ",
                                           "$(BUILD)/entry_asm.o: private FLAGS += "]}
    assert re.findall(r"^GUI_RESTART_CALL_OBJECTS := (.*)$", dc, flags=re.M) == \
        ["build/dc/src/core/vmu_native_heap.o build/dc/src/apps/games_retail.o"]
    flag = toy[toy.index("ifeq ($(TOY_HEAP_CALL),1)"):]
    assert flag.index("$(BUILD)/entry_asm.o: private FLAGS += -DKUI_NATIVE_HEAP_RESTART_CALL=1") < \
        flag.index("else ifneq ($(TOY_HEAP_CALL),0)")
    # F-1 later kinds round 1b (docs/cdda-f1-later-round-1b-spec.md 3.5): K-UI's
    # withdraw value for the second start-up form's records is set on
    # games_retail.o only; the switch KUI_NATIVE_EARLY_P2_FORM2 on K-UI's three
    # objects (the discovery, the resolution cache, the launch check) and in
    # the CD music reader's recipe flag, and in no other makefile.
    assert switch_sites("KUI_NATIVE_EARLY_P2_FORM2_ALLOWED") == \
        {"Makefile.dc": ["build/dc/src/apps/games_retail.o: CPPFLAGS += "]}
    assert switch_sites("KUI_NATIVE_EARLY_P2_FORM2") == \
        {"Makefile.dc": ["$(GUI_EARLY_P2_FORM2_OBJECTS): CPPFLAGS += "],
         "Makefile.vmu-native-toy-suite": ["FLAGS += ", "NATIVE_FLAGS += "]}
    assert re.findall(r"^GUI_EARLY_P2_FORM2_OBJECTS := (.*\n.*)$", dc, flags=re.M) == \
        ["build/dc/src/core/vmu_native_discovery.o \\\n    build/dc/src/core/vmu_native_resolution_cache.o "
         "build/dc/src/apps/games_retail.o"]
    flag = toy[toy.index("ifeq ($(TOY_EARLY_P2_FORM2),1)"):]
    assert flag.index("NATIVE_FLAGS += -DKUI_NATIVE_EARLY_P2_FORM2=1") < flag.index("else ifneq ($(TOY_EARLY_P2_FORM2),0)")
    # A new data-dependent classification after sdk_at and the prefix hash.
    # Only the same three objects, with separate withdrawal in games_retail.
    assert switch_sites("KUI_NATIVE_EARLY_P2_FORM3") == switch_sites("KUI_NATIVE_EARLY_P2_FORM2")
    assert switch_sites("KUI_NATIVE_EARLY_P2_FORM3_ALLOWED") == switch_sites("KUI_NATIVE_EARLY_P2_FORM2_ALLOWED")
    # F-1 later kinds round 3 (docs/cdda-f1-later-round-3-spec.md 3.3, 3.7):
    # K-UI's withdraw value for the late programs is set on games_retail.o
    # only; the switch KUI_NATIVE_LATE_ROUTE on K-UI's two objects (the rows,
    # the launch check) and in the CD music reader's recipe flag (its stage,
    # front page, worker and entry, and the front page's host scenarios), and
    # in no other makefile.
    assert switch_sites("KUI_NATIVE_LATE_ROUTE_ALLOWED") == \
        {"Makefile.dc": ["build/dc/src/apps/games_retail.o: CPPFLAGS += "]}
    assert switch_sites("KUI_NATIVE_LATE_ROUTE") == \
        {"Makefile.dc": ["$(GUI_LATE_ROUTE_OBJECTS): CPPFLAGS += "],
         "Makefile.vmu-native-toy-suite": ["FLAGS += ", "NATIVE_FLAGS += ", "TOY_WIRE_TICK_FLAG += "]}
    assert re.findall(r"^GUI_LATE_ROUTE_OBJECTS := (.*)$", dc, flags=re.M) == \
        ["build/dc/src/core/vmu_native_heap.o build/dc/src/apps/games_retail.o"]
    flag = toy[toy.index("ifeq ($(TOY_LATE_ROUTE),1)"):]
    assert flag.index("NATIVE_FLAGS += -DKUI_NATIVE_LATE_ROUTE=1") < flag.index("else ifneq ($(TOY_LATE_ROUTE),0)")
    # Fix A1 (docs/cdda-disc-check-a1-spec.md 3.7): KUI_NATIVE_DISC_CHECK_PASS
    # is set only by the CD music reader's recipe flag (its stage and worker),
    # in no other makefile and on no K-UI object.
    assert switch_sites("KUI_NATIVE_DISC_CHECK_PASS") == \
        {"Makefile.vmu-native-toy-suite": ["FLAGS += ", "NATIVE_FLAGS += "]}
    # Fix S1 (docs/cdda-s1-zero-tail-cache-spec.md 3.4): KUI_NATIVE_CACHED_ZERO_TAIL
    # is set only by the CD music reader's recipe flag (its stage), on the toy
    # suite's two flag lines, in no other makefile and on no K-UI object.
    assert switch_sites("KUI_NATIVE_CACHED_ZERO_TAIL") == \
        {"Makefile.vmu-native-toy-suite": ["FLAGS += ", "NATIVE_FLAGS += "]}
    # Fix S5 (docs/cdda-s5-cached-route-bind-spec.md 3.4): KUI_NATIVE_CACHED_ROUTE_BIND
    # is set only by the CD music reader's recipe flag TOY_ROUTE_BIND_CACHED, on
    # the toy suite's two flag lines, which needs TOY_LATE_ROUTE=1 and
    # TOY_ZERO_TAIL_CACHED=1; in no other makefile and on no K-UI object.
    assert switch_sites("KUI_NATIVE_CACHED_ROUTE_BIND") == \
        {"Makefile.vmu-native-toy-suite": ["FLAGS += ", "NATIVE_FLAGS += "]}
    flag = toy[toy.index("ifeq ($(TOY_ROUTE_BIND_CACHED),1)"):]
    flag = flag[:flag.index("else ifneq ($(TOY_ROUTE_BIND_CACHED),0)")]
    assert "ifneq ($(TOY_LATE_ROUTE),1)" in flag and "ifneq ($(TOY_ZERO_TAIL_CACHED),1)" in flag
    assert flag.index("ifneq ($(TOY_ZERO_TAIL_CACHED),1)") < flag.index("NATIVE_FLAGS += -DKUI_NATIVE_CACHED_ROUTE_BIND=1")
    # Fix S2 (docs/cdda-s2-prefix-sha-spec.md 3.4): KUI_NATIVE_ZERO_TAIL_MARKS
    # is set on one line of Makefile.dc, for K-UI's two objects (the rows, the
    # launch check), in no other makefile and by no reader recipe.
    assert switch_sites("KUI_NATIVE_ZERO_TAIL_MARKS") == \
        {"Makefile.dc": ["$(GUI_ZERO_TAIL_MARKS_OBJECTS): CPPFLAGS += "]} and \
        re.findall(r"^GUI_ZERO_TAIL_MARKS_OBJECTS := (.*)$", dc, flags=re.M) == \
        ["build/dc/src/core/vmu_native_heap.o build/dc/src/apps/games_retail.o"]
    # F-1 later kinds round 2b (docs/cdda-f1-later-round-2b-spec.md 3.6, 3.7):
    # K-UI's withdraw value for the DIRECT32 restart rows is set on
    # games_retail.o only; the switch KUI_NATIVE_HEAP_RESTART_DIRECT on K-UI's
    # three objects (the rows and Roadsters' routine proof, the resolution
    # cache's proof pass, the launch check) and in the CD music reader's
    # recipe flag (its stage, worker and entry), and in no other makefile.
    assert switch_sites("KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED") == \
        {"Makefile.dc": ["build/dc/src/apps/games_retail.o: CPPFLAGS += "]}
    # C-L kit G (docs/cdda-cl-batch1-port.md): Cool Boarders Burrrn's own
    # trial reader, TOY_BURRRN, also sets it on its stage and worker, and
    # never on its entry, so that reader does not publish bit 22. Nor does
    # Marionette Handler's reader (docs/cdda-hidden-start-study.md 7.2,
    # TOY_HEAP_CALLERS), which has it on its stage and worker. Nor does reader
    # M (docs/cdda-nine-mb-programs-study.md 7.2, TOY_PLASMA_E), likewise.
    assert switch_sites("KUI_NATIVE_HEAP_RESTART_DIRECT") == \
        {"Makefile.dc": ["$(GUI_RESTART_DIRECT_OBJECTS): CPPFLAGS += "],
         "Makefile.vmu-native-toy-suite": ["$(STAGE_OBJ): private FLAGS += ",
                                           "NATIVE_FLAGS += -DKUI_NATIVE_BURRRN=1 ",
                                           "$(STAGE_OBJ): private FLAGS += ", "NATIVE_FLAGS += ",
                                           "$(STAGE_OBJ): private FLAGS += ", "NATIVE_FLAGS += ",
                                           "$(BUILD)/entry_asm.o: private FLAGS += ",
                                           "$(STAGE_OBJ): private FLAGS += -DKUI_NATIVE_PLASMA_E=1 ",
                                           "NATIVE_FLAGS += -DKUI_NATIVE_PLASMA_E=1 "]}
    burrrn = toy[toy.index("ifeq ($(TOY_BURRRN),1)"):]
    burrrn = burrrn[:burrrn.index("else ifneq ($(TOY_BURRRN),0)")]
    assert burrrn.count("-DKUI_NATIVE_HEAP_RESTART_DIRECT=1") == 2
    assert "entry_asm.o" not in burrrn
    assert "$(TOY_HEAP_DIRECT)" in burrrn and toy.index("ifeq ($(TOY_BURRRN),1)") < \
        toy.index("ifeq ($(TOY_HEAP_DIRECT),1)")
    callers = toy[toy.index("ifeq ($(TOY_HEAP_CALLERS),1)"):]
    callers = callers[:callers.index("else ifneq ($(TOY_HEAP_CALLERS),0)")]
    assert callers.count("-DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_CALLERS=1") == 2 == \
        toy.count("-DKUI_NATIVE_HEAP_RESTART_CALLERS=1")
    assert "entry_asm.o" not in callers and "ifneq ($(TOY_HEAP_ROUTINE)$(TOY_HEAP_CALL)$(TOY_HEAP_DIRECT)" \
        "$(TOY_BURRRN)$(TOY_GD_SOUND_READ),11000)" in callers
    plasma = toy[toy.index("ifeq ($(TOY_PLASMA_E),1)"):]
    plasma = plasma[:plasma.index("else ifneq ($(TOY_PLASMA_E),0)")]
    assert plasma.count("-DKUI_NATIVE_PLASMA_E=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1") == 2 == \
        toy.count("-DKUI_NATIVE_PLASMA_E=1")
    assert "entry_asm.o" not in plasma and \
        "ifneq ($(TOY_SG2)$(TOY_HEAP_CALL)$(TOY_BURRRN)$(TOY_HEAP_DIRECT),1100)" in plasma
    # Shutokou Battle's trial reader (docs/cdda-shutokou-trial-study.md 7.2):
    # one more call row, on the stage alone, on top of TOY_HEAP_DIRECT.
    assert switch_sites("KUI_NATIVE_HEAP_RESTART_TWIN") == \
        {"Makefile.vmu-native-toy-suite": ["$(STAGE_OBJ): private FLAGS += "]}
    # K-UI's part (7.4) is on the four objects that know the row. Its launch
    # check asks for the reader's bits 24 and 22.
    assert switch_sites("KUI_NATIVE_TWIN_START") == \
        {"Makefile.dc": ["$(GUI_TWIN_START_OBJECTS): CPPFLAGS += "]}
    assert re.findall(r"^GUI_TWIN_START_OBJECTS := (.*\n.*)$", dc, flags=re.M) == \
        ["build/dc/src/core/vmu_native_heap.o build/dc/src/core/vmu_native_layout.o \\\n    "
         "build/dc/src/core/vmu_native_resolution_cache.o build/dc/src/apps/games_retail.o"]
    assert re.findall(r"^GUI_RESTART_DIRECT_OBJECTS := (.*\n.*)$", dc, flags=re.M) == \
        ["build/dc/src/core/vmu_native_heap.o \\\n    build/dc/src/core/vmu_native_resolution_cache.o "
         "build/dc/src/apps/games_retail.o"]
    flag = toy[toy.index("ifeq ($(TOY_HEAP_DIRECT),1)"):]
    assert flag.index("NATIVE_FLAGS += -DKUI_NATIVE_HEAP_RESTART_DIRECT=1") < \
        flag.index("else ifneq ($(TOY_HEAP_DIRECT),0)")

    # The SDK check starts with that discovery wherever it runs: the layout
    # step needs it resolved, the launcher's and the stage's checks start with
    # the layout step.
    assert layout.count("if(result!=KUI_VMU_NATIVE_RESOLVED ||\n"
                        "       !layout_from_bound(image,n,&fresh,&layout LAYOUT_RULES_ARG(rules) "
                        "LAYOUT_RULES_ARG(&applied))) return false;") == 1
    build = resolution[resolution.index("static bool discover(const void *image,size_t n,uint32_t load,"):]
    build = build[:build.index("enum kui_vmu_native_heap_result heap=")]
    assert "if(!kui_vmu_native_discover_layout_rules(image,n,load,&r->driver,&r->layout,source," in build
    assert "kui_vmu_native_discover_layout_prefixed(image,n,load,&r->driver,&r->layout,source))return false;" in build
    assert "kui_vmu_native_discover_layout(image,n,load,&r->driver,&r->layout)) return false;" in build
    assert "if(!kui_vmu_native_discover_layout(image,bytes,load,&native_driver,&passive_layout)) {" in stage

    # The combined module's stage: the program is the boot file's bytes or a
    # proved prefix of them, and each of its three builds of the check stops
    # where that discovery does not resolve.
    def flat(text):
        return "".join(text.split())
    retail = flat((ROOT / "src/loader/retail_stage.c").read_text())
    probe = flat((ROOT / "src/loader/vmu_native_heap_probe_stage.c").read_text())
    scope = (ROOT / "src/loader/native_proof_cache_scope.inc").read_text()
    assert "#else" "exec_bytes=manifest.boot_bytes;" in retail
    assert flat("""if(!native_program_extent((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
        exec_bytes,KUI_RETAIL_EXEC_ADDRESS,&program_bytes)) native_report(2u,13u);""") in probe
    assert "exec_bytes=(uint32_t)program_bytes;" in probe
    passive = flat((ROOT / "src/loader/vmu_native_passive_stage.inc").read_text())
    assert flat("""if(named>=exec_bytes || !native_zero_tail_proof((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
        exec_bytes,KUI_RETAIL_EXEC_ADDRESS,named)) return;""") in passive
    assert "exec_bytes=named;native_zero_tail=true;" in passive
    assert "if(!mapping_cached&&native_zero_tail){exec_bytes=whole_bytes;native_zero_tail=false;}" in probe
    extent = (ROOT / "src/core/vmu_native_program.c").read_text()
    extent = extent[extent.index("bool kui_vmu_native_program_extent("):]
    assert re.findall(r"\*out=([^;]+);", extent) == ["arena_tail(image,n,load)", "prefix"]
    assert "size_t prefix=n-IP_BYTES;" in extent
    assert flat("""if(!kui_native_stage_cached_discover_image((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
        exec_bytes,KUI_RETAIL_EXEC_ADDRESS,&detail))native_report(2u,detail);""") in probe
    assert ".Ldiscover_proof: .long C(kui_native_stage_discover_image)" in scope
    assert flat("""if(!kui_vmu_native_discover_layout((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
        exec_bytes,KUI_RETAIL_EXEC_ADDRESS,&native_driver,&passive_layout)) native_report(2u,10u);""") in probe
    assert flat("""int driver=kui_vmu_native_discover((const void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
        exec_bytes,KUI_RETAIL_EXEC_ADDRESS,&native_driver);""") in probe
    assert flat("""else if(driver!=KUI_VMU_NATIVE_RESOLVED || heap!=KUI_VMU_NATIVE_HEAP_FOUND)
        native_report(2u,heap==KUI_VMU_NATIVE_HEAP_FOUND?0u:(uint32_t)heap);""") in probe

    # The same code, whole.
    moved = [(name, path, pinned(path, begin, end)) for name, path, begin, end, digest in PINS
             if pinned(path, begin, end) != digest]
    assert not moved, "pinned SDK-check code changed (see PINS in this file for what to answer first):\n" + \
        "\n".join(f"  {name}: {path} is now {digest}" for name, path, digest in moved)

    # The launcher searches only where it could not hold the program, and only
    # for a combined module whose launch reads the program anyway. N1
    # (docs/cdda-sg2-plasma-study.md 7.3) hands the same pass the package,
    # seed slot and lease (empty without KUI_NATIVE_LARGE_ROWS): with a reader
    # that publishes bit 2 it can only admit a reviewed record of a program
    # whose size, CRC-32 and SHA-256 equal its row's; any other program gets
    # the witness answer as before.
    assert preflight.count("native_cache_scan_large(") == 2
    assert ("return too_large && dual && source_proof?\n"
            "            native_cache_scan_large(image,map,log,cancel,source_proof NATIVE_LARGE_ROWS_ARGS):"
            "NATIVE_CACHE_SKIPPED;") in preflight
    print("PASS native witness: the launcher's 32-word table and four bounds are the Maple discovery's; "
          "sdk_at tests the table first and is the only way to a resolved driver; "
          f"the launcher's and the stage's checks start with that discovery; {len(PINS)} pieces of that code are pinned whole")


if __name__ == "__main__":
    main()
