#!/usr/bin/env python3
"""Tiny PS1-like disc images for testing src/discid.c (make test-discid):
an ISO 9660 file system holding SYSTEM.CNF, as .iso (2048-byte sectors),
.bin + .cue (raw 2352, mode 2), .m3u, an uncompressed CHD v5 and a .pbp
with a PARAM.SFO. Usage: make_test_discs.py OUTDIR"""
import os, struct, sys

def iso(boot):
    cnf = ("BOOT = cdrom:\\%s;1\r\nTCB = 4\r\nEVENT = 10\r\nSTACK = 801FFFF0\r\n" % boot).encode()
    secs = [bytes(2048)] * 20
    def rec(lba, size, name, flags):
        n = len(name)
        r = struct.pack("<BBII", 0, 0, lba, 0)[:2] + struct.pack("<I", lba) + struct.pack(">I", lba) \
            + struct.pack("<I", size) + struct.pack(">I", size) + bytes(7) + bytes([flags, 0, 0]) \
            + struct.pack("<H", 1) + struct.pack(">H", 1) + bytes([n]) + name
        if len(r) % 2: r += b"\0"
        return bytes([len(r)]) + r[1:]
    root = rec(18, 2048, b"\0", 2) + rec(18, 2048, b"\1", 2) + rec(20, 2048, (boot + ";1").encode(), 0) + rec(19, len(cnf), b"SYSTEM.CNF;1", 0)
    pvd = bytearray(2048)
    pvd[0:6] = b"\x01CD001"
    pvd[156:156 + 34] = rec(18, 2048, b"\0", 2)
    secs[16] = bytes(pvd)
    secs[17] = b"\xffCD001" + bytes(2042)
    secs[18] = root.ljust(2048, b"\0")
    secs[19] = cnf.ljust(2048, b"\0")
    secs.append(b"PS-X EXE".ljust(2048, b"\0"))  # sector 20: the boot executable (a header, no code)
    return secs

def raw(secs):
    out = bytearray()
    for i, s in enumerate(secs):
        m, sec = divmod(i + 150, 75)
        mm, ss = divmod(m, 60)
        bcd = lambda v: (v // 10) << 4 | v % 10
        out += b"\0" + b"\xff" * 10 + b"\0" + bytes([bcd(mm), bcd(ss), bcd(sec), 2]) + bytes(8) + s + bytes(280)
    return bytes(out)

def chd(rawdata, path):
    unit, hunk = 2448, 2448 * 8
    units = b"".join(rawdata[i:i + 2352] + bytes(96) for i in range(0, len(rawdata), 2352))
    nh = (len(units) + hunk - 1) // hunk
    units = units.ljust(nh * hunk, b"\0")
    mapoff = 124
    first = (mapoff + 4 * nh + hunk - 1) // hunk
    hdr = b"MComprHD" + struct.pack(">II4IQQQII", 124, 5, 0, 0, 0, 0, len(units), mapoff, 0, hunk, unit) + bytes(60)
    body = hdr + b"".join(struct.pack(">I", first + i) for i in range(nh))
    with open(path, "wb") as f:
        f.write(body.ljust(first * hunk, b"\0") + units)

def pbp(discid, path):
    keys = b"DISC_ID\0TITLE\0"
    data = discid.encode().ljust(16, b"\0") + b"Test\0".ljust(16, b"\0")
    ents = struct.pack("<HHIII", 0, 0x0204, len(discid) + 1, 16, 0) + struct.pack("<HHIII", 8, 0x0204, 5, 16, 16)
    kt = 20 + len(ents)
    dt = kt + len(keys)
    sfo = b"\0PSF" + struct.pack("<IIII", 0x101, kt, dt, 2) + ents + keys + data
    hdr = b"\0PBP" + struct.pack("<I", 0x10000) + struct.pack("<8I", 40, 40 + len(sfo), *([40 + len(sfo)] * 6))
    open(path, "wb").write(hdr + sfo)

out = sys.argv[1]
os.makedirs(out, exist_ok=True)
secs = iso("SLUS_008.92")
open(os.path.join(out, "cooked.iso"), "wb").write(b"".join(secs))
r = raw(iso("SCES_012.34"))
open(os.path.join(out, "Game (Track 1).bin"), "wb").write(r)
open(os.path.join(out, "game.cue"), "w").write('FILE "Game (Track 1).bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
open(os.path.join(out, "multi.m3u"), "w").write("# discs\ngame.cue\ncooked.iso\n")
chd(raw(iso("SLPS_017.01")), os.path.join(out, "game.chd"))
chd(r, os.path.join(out, "same.chd"))  # (game.cue's disc as a CHD: RetroAchievements' hash must match)
pbp("SCUS94163", os.path.join(out, "eboot.pbp"))
open(os.path.join(out, "junk.bin"), "wb").write(bytes(100000))
