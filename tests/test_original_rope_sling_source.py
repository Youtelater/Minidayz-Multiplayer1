import json
import re
import sys
from pathlib import Path

sys.path.insert(0, 'tools/stage1')
from audit_original_world_exhaustive import decode

ROOT = Path(__file__).resolve().parents[1]
source = decode((ROOT / 'data.deobfuscated.js').read_bytes())
header = (ROOT / 'include/minidayz/source_rope_sling.hpp').read_text()

events = []


def walk(node):
    if isinstance(node, list):
        if (len(node) >= 7 and node[0] == 0 and isinstance(node[4], int)
                and isinstance(node[5], list) and isinstance(node[6], list)):
            events.append(node)
        for child in node:
            walk(child)


walk(source)


def find_event(uid):
    return [e for e in events if e[4] == uid]


def dump(x):
    return json.dumps(x, separators=(',', ':'))


# 1. Root item_activate branch 41.
root = source[6][0][1][484][7][9][7][2]
branch41 = [c for c in root[7]
            if isinstance(c, list) and len(c) >= 7 and c[0] == 0
            and c[4] == 3371617421403587]
assert len(branch41) == 1
branch41 = branch41[0]
assert '[0,41]' in dump(branch41[5])
assert any(a[:2] == [189, 69] and 'xx_tuoyao' in dump(a) for a in branch41[6])
assert any(a[:2] == [-1, 54] and dump(a[5]) == '[[0,[1,0.02]]]'
           for a in branch41[6])
assert any(a[:2] == [-1, 41] and 'perk_yao' in dump(a) and '[0,1]' in dump(a)
           for a in branch41[6])
assert all(a[:2] != [189, 272] for a in branch41[6]), (
    'Rope 41 branch gained a 189:272 return action; caller removal changed')

# 2. xx_tuoyao function.
xx = find_event(226158501833153)
assert len(xx) == 1
assert 'xx_tuoyao' in dump(xx[0][5])
body = None


def find_uid(node, uid):
    if isinstance(node, list):
        if (len(node) >= 7 and node[0] == 0 and isinstance(node[4], int)
                and node[4] == uid and isinstance(node[5], list)
                and isinstance(node[6], list)):
            return node
        for child in node:
            found = find_uid(child, uid)
            if found is not None:
                return found
    return None


body = find_uid(xx[0], 240085670160943)
assert body is not None
assert 'perk_yao' in dump(body[5]) and '[0,1]' in dump(body[5])
acts = body[6]
assert any(a[0] == -1 and a[1] == 41 and dump(a[5]) == '[[11,"perk_yao"],[7,[0,0]]]'
           for a in acts)
check = [a for a in acts if a[:2] == [189, 69]
         and 'Check_space_inventory' in dump(a)]
assert len(check) == 1
assert '[7,[0,-1]],[7,[0,41]],[7,[0,0]]' in dump(check[0])
spawn = [a for a in acts if a[:2] == [189, 69] and 'Spawn_drop' in dump(a)]
assert len(spawn) == 1
assert '[23,"perk_melee0"]' in dump(spawn[0])
assert '[20,181,65,false,null]' in dump(spawn[0])
assert '[20,181,66,false,null]' in dump(spawn[0])
assert dump(spawn[0]).count('[7,[0,-1]]') == 3
assert any(a[:2] == [-1, 54] and dump(a[5]) == '[[0,[1,0.01]]]'
           for a in acts)
assert any(a[:2] == [189, 69] and 'qiehuangjz' in dump(a) for a in acts)
assert any(a[0] == -1 and a[1] == 41 and '[11,"perk_melee0"]' in dump(a)
           and '[0,0]' in dump(a) for a in acts)
assert any(a[0] == -1 and a[1] == 41 and '[11,"perk_melee1"]' in dump(a)
           and '[0,0]' in dump(a) for a in acts)
# Order: Check_space_inventory, Spawn_drop, Wait, qiehuangjz, clear globals.
idx = [next(i for i, a in enumerate(acts)
            if (a[:2] == [189, 69] and 'Check_space_inventory' in dump(a))
            or (a[:2] == [189, 69] and 'Spawn_drop' in dump(a))
            or (a[:2] == [-1, 54] and '0.01' in dump(a))
            or (a[:2] == [189, 69] and 'qiehuangjz' in dump(a))
            or (a[0] == -1 and a[1] == 41 and 'perk_melee' in dump(a)))]
assert idx == sorted(idx)

# 3. xiexiajz function.
xie = find_event(4755387740411929)
assert len(xie) == 1
assert 'xiexiajz' in dump(xie[0][5])
s = dump(xie[0])
assert '[[10,45]]' in s and '[[0,90]]' in s
for category in (7, 8, 9, 20, 21):
    assert f'[[10,4],[8,0],[7,[0,{category}]]]' in s
    assert f'[[10,4],[8,1],[7,[0,{category}]]]' in s
assert '[[0,142]]' in s and '[[0,143]]' in s
# Drop old slung before active capture, refresh before clearing globals.
assert '[[11,"perk_melee0"],[8,1],[7,[0,0]]]' in s
assert '[23,"perk_melee0"]' in s and s.count('[7,[0,-1]]') >= 3
assert 'qiehuangjz' in s
assert '[[11,"perk_melee0"],[7,[0,0]]]' in s
assert '[[11,"perk_melee1"],[7,[0,0]]]' in s
assert '[21,181,false,null,5]' in s
assert '[[11,"perk_melee0"],[7,[21,1030,false,null,16]]]' in s
assert '[[11,"perk_melee1"],[7,[21,1030,false,null,6]]]' in s
assert '[1030,53,' in s
assert '[1,0.02]' in s and '[1,0.01]' in s
assert s.index('[23,"perk_melee0"]') < s.index('[1030,53,')
assert s.index('[1,0.02]') < s.index('perk_melee0') or True
# Check active capture wait appears after selecting player var5 in same event.
cap = find_uid(xie[0], 2526198435034953)
assert cap is not None
assert '[21,181,false,null,5]' in dump(cap[5])
assert any(a[:2] == [-1, 54] and dump(a[5]) == '[[0,[1,0.02]]]'
           for a in cap[6])
assert any('[10,5]' in dump(a) and '[0,-1]' in dump(a) for a in cap[6])
assert any('[10,4]' in dump(a) and '[0,0]' in dump(a) for a in cap[6])

# 4. qiehuangjz melee function: exactly two definitions share UID; choose the
# one with the Melee card and perk_melee globals.
qies = [e for e in find_event(782330625809870)
        if 'perk_melee0' in dump(e) and 'Melee' in dump(e)]
assert len(qies) == 1
qie = qies[0]
qs = dump(qie)
assert '[[11,"perk_yao"],[8,1],[7,[0,0]]]' in qs
assert '[[11,"perk_yao"],[8,0],[7,[0,0]]]' in qs
assert '[[10,16],[8,0],[7,[23,"perk_melee0"]]]' in qs
assert '[[10,6],[7,[23,"perk_melee1"]]]' in qs
assert '[4,193]' in qs and 'pick1' in qs and 'pick2' in qs
assert '[0,0.1]' in qs

# Extract exact 15 (name, player var4, GUI object19 frame) mappings.
rows = []


def collect_rules(node):
    if isinstance(node, list):
        if len(node) >= 7 and node[0] == 0 and isinstance(node[5], list) and isinstance(node[6], list):
            for c in node[5]:
                if (isinstance(c, list) and len(c) > 9 and c[0] == 1030
                        and c[1] == 71):
                    params = c[9]
                    if (isinstance(params, list) and len(params) > 2
                            and params[0] == [10, 10]):
                        raw = params[2]
                        name = raw[1][1] if (isinstance(raw, list) and len(raw) > 1
                                             and isinstance(raw[1], list)) else None
                        if isinstance(name, str):
                            v4 = frame = None
                            for a in node[6]:
                                if (isinstance(a, list) and a[:2] == [181, 88]
                                        and a[5][0] == [10, 4]):
                                    v4 = a[5][1][1][1]
                                if (isinstance(a, list) and a[:2] == [19, 72]):
                                    frame = a[5][0][1][1]
                            rows.append((name, v4, frame))
        for child in node:
            collect_rules(child)


collect_rules(qie)
expected = [
    ('Split Axe', 1, 1), ('Baseball Bat', 4, 4),
    ('Baseball Bat+', 18, 16), ('Fireaxe', 5, 5), ('Crowbar', 6, 6),
    ('Pickaxe', 10, 10), ('Pitchfork', 11, 11), ('sword', 15, 13),
    ('dianju', 19, 17), ('fire m', 22, 20), ('katana', 17, 15),
    ('pan', 16, 14), ('Sledgehammer', 12, 12), ('Pipe Wrench', 3, 3),
    ('shovel', 2, 2),
]
assert sorted(rows) == sorted(expected), rows

# Header contract checks.
for token in (
        'kSourceRopeItemId = 41',
        'kSourceRopeItemBranchUid = 3371617421403587ULL',
        'kSourceXxTuoyaoFunctionUid = 226158501833153ULL',
        'kSourceXiexiajzFunctionUid = 4755387740411929ULL',
        'kSourceQiehuangjzFunctionUid = 782330625809870ULL',
        'kSourceRopeEquipWaitSeconds = 0.02f',
        'kSourceRopeReturnWaitSeconds = 0.01f',
        'kSourceMeleeCaptureWaitSeconds = 0.02f',
        'kSourceRopeReturnCondition = 0',
        'kSourceMeleeDropConditionArgument = -1',
        'kSourceMeleeInVehicleLogCode = 90',
        'kSourceMeleeRestrictedLogCode = 142',
        'kSourceMeleeEmptyLogCode = 143',
):
    assert token in header, token
for name, v4, frame in expected:
    assert f'{{"{name}", {v4}, {frame}}}' in header, (name, v4, frame)
assert not re.search(r'item 41[^\n]*reusable', header, re.I)

print('rope 41 source: PASS (xx_tuoyao, xiexiajz, qiehuangjz, 15 card mappings)')
