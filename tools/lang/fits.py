#!/usr/bin/env python3
"""Which texts do not fit on which LCD, with the font of the standard theme.
Usage: fits.py <rockbox source dir> <dir with the .fnt files>"""
import struct, sys, re, os, importlib.util, io, contextlib
src, fonts = sys.argv[1:3]; sys.argv = ["x", src]
spec = importlib.util.spec_from_file_location("m", os.path.join(os.path.dirname(os.path.abspath(__file__)), "mklang.py")); m = importlib.util.module_from_spec(spec)
with contextlib.redirect_stdout(io.StringIO()): spec.loader.exec_module(m)
def font(name):
    b = open("%s/%s.fnt" % (fonts, name), "rb").read()
    mw, h, asc, depth = struct.unpack("<HHHH", b[4:12]); first, dc, size, nb, no, nw = struct.unpack("<6I", b[12:36])
    long = nb >= 0xFFDB; at = 36 + nb; at = (at + 3) & ~3 if long else (at + 1) & ~1
    off = struct.unpack("<%d%s" % (no, "I" if long else "H"), b[at:at + no * (4 if long else 2)]); at += no * (4 if long else 2); w = b[at:at + nw]
    def width(s):
        t = 0
        for c in s:
            i = ord(c) - first
            if not 0 <= i < size: i = dc - first
            t += w[i]
        return t
    return width
LCD = {"video": (320, 12, 22, 34, 14, "15-Adobe-Helvetica"), "color": (220, 8, 17, 25, 12, "12-Adobe-Helvetica"), "nano": (176, 6, 14, 20, 9, "12-Adobe-Helvetica"),
       "4g": (160, 4, 13, 21, 7, "12-Adobe-Helvetica"), "mini": (138, 3, 11, 19, 7, "12-Adobe-Helvetica")}
band = "PLAYING_ON CONNECTED_TO CONNECTING_TO NOT_CONNECTED NO_DEVICE TURN_ON_PAIRING N_FOUND CHOOSE NOTHING_FOUND".split()
row = "SEARCH_AGAIN DISCONNECT FIND_DEVICES FIND_ANOTHER FORGET_SAVED SETTINGS CONNECT ABOUT".split()
line = "CONNECTING_IPAIR PLUG_IN NOT_CONNECTED_TO DISCONNECTING STOP_WAITING".split()
for n, (W, P, IS, IL, ch, f) in LCD.items():
    for code, files, t in m.LANGS:
        g = f if code not in ("ja", "ko", "zh", "tw") else ("16-WenQangYi-Song" if W >= 320 else "12-Galmuri9" if code == "ko" else "12-WenQangYi-Song")
        w = font(g); d = dict(zip(m.IDS, t)); bad = []
        for i in band: bad += [(i, w(d[i]) - (W - 3*P - IL))]
        for i in row: bad += [(i, w(d[i]) - (W - 3*P - IS - ch))]
        for i in line: bad += [(i, w(d[i]) - (W - 2*P))]
        bad += [("PLUGGED_IN", w(d["PLUGGED_IN"]) - {"video": 180, "color": 119, "nano": 98}.get(n, 999))]
        a = w(d["AUTO_OFF"]) + w(d["N_MIN"] % 30) + P; bad += [("AUTO_OFF+N_MIN", a - (W - 3*P - IS - ch))]
        a = w(d["LOOK"]) + max(w(d["DARK"]), w(d["LIGHT"])) + P; bad += [("LOOK+DARK", a - (W - 3*P - IS))]
        a = w(d["SOUND"]) + max([w(d["NEEDS_UPDATE"])] + [w(d[x]) for x in "ORIGINAL MORE_BASS CLEAR_VOCALS CLASSICAL CUSTOM".split()]) + P; bad += [("SOUND+style", a - (W - 3*P - IS - ch))]
        a = w(d["NO"]) + max(w(d[x]) for x in "FORGET FIND RESET".split()); bad += [("buttons", a + 12 - (W*86//100 - 2*(16 if W >= 320 else 9 if W >= 176 else 6)))]
        bad += [("FULLER", w(d["FULLER"]) + w("+12.5") + 25 - (W - 3*P))]
        bad = ["%s +%d" % b for b in bad if b[1] > 0]
        if bad: print(n, code, "; ".join(bad))
