#!/usr/bin/env python3
"""Builds src/stats_data.c: for each PS1 game (by disc ID), where it keeps a
few numbers worth showing on the second screen (money, health, lives...),
found in libretro-database's cheat files (CC BY-SA 4.0, credited in the app's
licence notes): a cheat called "Infinite Money" whose code writes one address
tells where the money is.

Usage: make_stats.py LIBRETRO_DATABASE   (a checkout with
  "cht/Sony - PlayStation" and "metadat/redump/Sony - PlayStation.dat")
"""
import os, re, sys

DB = sys.argv[1] if len(sys.argv) > 1 else "../libretro/libretro-database"
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")

# what a stat is called on screen, and the words in cheat names that mean it
STATS = [
    ("HP", r"hp|health|life energy|vitality|hit points"),
    ("MP", r"mp|magic|magic points|mana"),
    ("Lives", r"lives|life|lifes"),
    ("Money", r"money|gold|gil|cash|coins|zenny|dollars|credits|funds|g"),
    ("Ammo", r"ammo|ammunition|bullets"),
    ("Time", r"time"),
    ("Hearts", r"hearts"),
    ("Rings", r"rings"),
    ("Energy", r"energy|power"),
    ("Score", r"score|points"),
]
DEVICES = r"\((GameShark|Game Buster|Xploder|Action Replay|Pro Action Replay|Code Breaker|Caetla|GoldFinger|Equalizer|Datel|Unknown)[^)]*\)"
VERB = r"(?:infinite|inf\.?|unlimited|max(?:imum)?|have max|full|always (?:have )?max)"
SKIP = re.compile(r"\b(p2|player ?2|2p|enemy|enemies|boss|cpu|opponent|vs|team ?2|max(?:imum)? (?:hp|mp|health|magic)|level|exp|xp)\b", re.I)


def serials():
    names = {}
    text = open(os.path.join(DB, "metadat/redump/Sony - PlayStation.dat"), encoding="utf-8", errors="replace").read()
    for block in re.finditer(r"game \((.*?)\n\)", text, re.S):
        b = block.group(1)
        n = re.search(r'\bname "([^"]+)"', b)
        s = re.search(r'\bserial "([^"]+)"', b)
        if not n:
            continue
        for s in re.findall(r'\bserial "([^"]+)"', b):
            for x in re.split(r"[,/]", s):
                m = re.match(r"\s*([A-Z]{4})[-_ ]?(\d{3})\.?(\d{2})", x)
                if m:
                    names.setdefault(n.group(1), set()).add("%s-%s%s" % m.groups())
    return names


def parse_codes(code):
    parts = code.replace(" ", "+").split("+")
    if len(parts) % 2:
        return None
    pairs = []
    for i in range(0, len(parts), 2):
        a, v = parts[i].upper(), parts[i + 1].upper()
        if not re.fullmatch(r"[0-9A-F]{8}", a) or not re.fullmatch(r"[0-9A-F?]{4}", v):
            return None
        pairs.append((a, v))
    if len(pairs) == 1:
        a = pairs[0][0]
        if a[:2] == "80": return (2, int(a[2:], 16))
        if a[:2] == "30": return (1, int(a[2:], 16))
        return None
    if len(pairs) == 2 and pairs[0][0][:2] == "80" and pairs[1][0][:2] == "80":
        a0, a1 = int(pairs[0][0][2:], 16), int(pairs[1][0][2:], 16)
        if a1 == a0 + 2: return (4, a0)
    return None


def stats_of(path):
    text = open(path, encoding="utf-8", errors="replace").read()
    descs = dict(re.findall(r'cheat(\d+)_desc\s*=\s*"([^"]*)"', text))
    codes = dict(re.findall(r'cheat(\d+)_code\s*=\s*"([^"]*)"', text))
    found = {}
    for i, d in sorted(descs.items(), key=lambda x: int(x[0])):
        if i not in codes or SKIP.search(d):
            continue
        dl = re.sub(r"\s*\((?:p1|player 1|1p)\)|\b(?:p1|player 1|1p)\b", "", d.lower()).strip(" -:")
        m = re.fullmatch(VERB + r"\s+(.+?)", dl)
        if not m:
            continue
        what = m.group(1).strip()
        for label, words in STATS:
            if label in found:
                continue
            if re.fullmatch(r"(?:" + words + r")", what):
                c = parse_codes(codes[i])
                if c and c[1] < 0x200000:
                    found[label] = c
                break
    return found


def main():
    names = serials()
    table = {}
    folder = os.path.join(DB, "cht/Sony - PlayStation")
    unmatched = 0
    for f in sorted(os.listdir(folder)):
        if not f.endswith(".cht"):
            continue
        base = re.sub(r"\s*" + DEVICES, "", f[:-4]).strip()
        ids = set(names.get(base, ()))
        for k in range(1, 7):
            ids |= names.get("%s (Disc %d)" % (base, k), set())
        if not ids:
            unmatched += 1
            continue
        st = stats_of(os.path.join(folder, f))
        if not st:
            continue
        for sid in sorted(ids):
            if sid not in table:
                table[sid] = st
    order = [s for s, _ in STATS]
    lines = []
    for sid in sorted(table):
        st = table[sid]
        items = ";".join("%s:%d:%06X" % (k, st[k][0], st[k][1]) for k in order if k in st)
        lines.append("%s|%s" % (sid, items))
    out = os.path.join(ROOT, "src", "stats_data.c")
    with open(out, "w") as o:
        o.write("/* Made by tools/make_stats.py from libretro-database's PlayStation cheat\n"
                " * files (CC BY-SA 4.0, https://github.com/libretro/libretro-database): don't\n"
                " * edit. Lines \"DISC-ID|Label:bytes:address;...\", sorted by disc ID. */\n")
        o.write("const char statsData[] =\n")
        for l in lines:
            o.write('\t"%s\\n"\n' % l)
        o.write("\t\"\";\n")
        o.write("const int statsCount = %d;\n" % len(lines))
    print("%d games with stats (%d cheat files not matched to a disc ID)" % (len(lines), unmatched))


main()
