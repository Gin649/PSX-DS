#!/usr/bin/env python3
"""Puts the built-in second screens (screens/*.txt: recorded map buttons and
HUD pieces, by disc ID) into the app: src/screens_data.c."""
import os, re

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
src = os.path.join(ROOT, "screens")
names = sorted(f for f in os.listdir(src) if f.endswith(".txt") and re.match(r"[A-Z0-9][A-Za-z0-9_.-]*\.txt$", f)) if os.path.isdir(src) else []


def c_str(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'


with open(os.path.join(ROOT, "src", "screens_data.c"), "w") as o:
    o.write("/* Made by tools/embed_screens.py from screens/*.txt: don't edit. */\n")
    o.write("#include <stddef.h>\n\n")
    o.write("/* file name, its text; ... NULL */\nconst char* const screensData[] = {\n")
    for n in names:
        text = open(os.path.join(src, n), encoding="utf-8", errors="replace").read()
        o.write("\t%s,\n\t%s,\n" % (c_str(n), c_str(text)))
    o.write("\tNULL,\n};\n")
print("%d built-in screen files" % len(names))
