#!/usr/bin/env python3
"""Makes apps/plugins/ipair_art.h: the icons (4 bit alpha) and the product
pictures (RGB565 + 4 bit alpha for colour LCDs, 2 bit grey + 1 bit mask for
grey ones) at the size each LCD needs. Usage: mkart.py OUT.h"""
import sys, json, os
from PIL import Image, ImageOps
H = os.path.dirname(os.path.abspath(__file__))
names = list(json.load(open(H + '/icons.json')))

# cond, icon sizes (small, big), stroke, header picture box, big picture box, colour
CLS = [
 ('LCD_WIDTH >= 320',                        22, 34, 2,   (96, 70), (150, 140), True),
 ('LCD_WIDTH >= 220',                        17, 25, 2,   (62, 46), (100, 100), True),
 ('LCD_DEPTH >= 16',                         14, 20, 2.6, (42, 31),  (76, 75), True),
 ('LCD_WIDTH >= 160',                        13, 21, 2.6, None,      (76, 75), False),
 ('1',                                       11, 19, 2.6, None,      (62, 61), False),
]

def nibbles(v):
    v = list(v)
    if len(v) & 1: v.append(0)
    return [(a << 4) | b for a, b in zip(v[::2], v[1::2])]

def arr(ctype, name, data, fmt='0x%02x'):
    o = ['static const %s %s[] = {' % (ctype, name)]
    per = 16 if fmt == '0x%02x' else 11
    for i in range(0, len(data), per):
        o.append('    ' + ','.join(fmt % d for d in data[i:i+per]) + ',')
    return '\n'.join(o + ['};', ''])

def icon(name, size, stroke):
    im = ImageOps.invert(Image.open('%s/ic/%s_%g.png' % (H, name, stroke)).convert('L'))
    return im.resize((size, size), Image.BOX if size > 16 else Image.LANCZOS)

def picture(src, box):
    im = Image.open('%s/%s.webp' % (H, src)).convert('RGBA')
    w, h = box
    s = min(w / im.width, h / im.height)
    size = (max(1, round(im.width * s)), max(1, round(im.height * s)))
    # resize with premultiplied alpha
    r, g, b, a = im.split()
    pre = [Image.composite(c, Image.new('L', im.size, 0), a).resize(size, Image.BOX) for c in (r, g, b)]
    a = a.resize(size, Image.BOX)
    px = []
    for i in range(size[0] * size[1]):
        x, y = i % size[0], i // size[0]
        al = a.getpixel((x, y))
        px.append(tuple(min(255, p.getpixel((x, y)) * 255 // max(1, al)) for p in pre) + (al,))
    return size, px

def rgb565(r, g, b):
    # the black case: neutral greys, and one level for its flat front, or
    # 16 bit colour turns the soft shading into green and black patches
    if max(r, g, b) < 72 and max(r, g, b) - min(r, g, b) < 10:
        m = (r + g + b) / 3
        v = 2 if m < 33 else round(m / 8.23)
        return (v << 11) | (v << 6) | v
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)

out = ['/* Made by mkart.py from the iPair tools, do not edit */', '#ifndef IPAIR_ART_H', '#define IPAIR_ART_H', '',
       'enum {', '    IC_NONE = -1,'] + ['    IC_%s,' % n for n in names] + ['    IC_COUNT', '};', '',
       'struct art_pic {', '    int w, h;', '    const unsigned short *rgb;      /* RGB565, colour LCDs */',
       '    const unsigned char *a;         /* 4 bit alpha, or 2 bit grey | 0x80 in bytes */', '};', '']
for n, (cond, small, big, stroke, box, wide, colour) in enumerate(CLS):
    out.append('#%s %s' % ('if' if n == 0 else 'elif' if cond != '1' else 'else', '' if cond == '1' else cond))
    out += ['#define ICON_S %d' % small, '#define ICON_L %d' % big, '']
    for tag, size in (('s', small), ('l', big)):
        use = names if tag == 's' else ['BT', 'PHONES', 'SPEAKER', 'CAR', 'CHECK', 'CLOSE']
        for nm in use:
            data = nibbles(min(15, (p + 8) // 17) for p in icon(nm, size, stroke).tobytes())
            out.append(arr('unsigned char', 'ic_%s_%s' % (tag, nm.lower()), data))
        out.append('static const unsigned char * const icons_%s[IC_COUNT] = {' % tag)
        out += ['    [IC_%s] = ic_%s_%s,' % (nm, tag, nm.lower()) for nm in use] + ['};', '']
    # any: a drawing for both models, for the screen without an iPair
    pics = [('any', 'any' if colour else 'any_grey', wide), ('big', 'std', wide), ('big_pro', 'pro', wide)]
    if box: pics += [('std', 'std', box), ('pro', 'pro', box)]
    for nm, src, bx in pics:
        (w, h), px = picture(src, bx)
        if colour:
            out.append(arr('unsigned short', 'pic_%s_rgb' % nm, [rgb565(r, g, b) for r, g, b, a in px], '0x%04x'))
            out.append(arr('unsigned char', 'pic_%s_a' % nm, nibbles(min(15, (a + 8) // 17) for *_, a in px)))
            out += ['static const struct art_pic pic_%s = { %d, %d, pic_%s_rgb, pic_%s_a };' % (nm, w, h, nm, nm), '']
        else:
            grey = []
            for i, (r, g, b, a) in enumerate(px):
                l = (r * 3 + g * 6 + b) // 10
                # the metal of the connector (above the case) in one grey
                plug = src != 'any_grey' and i < w * h // 2 and px[i // w * w + 1][3] < 128
                grey.append((0x80 | (0 if l < 60 else 2 if plug else 1 if l < 128 else 2 if l < 225 else 3)) if a >= 128 else 0)
            out.append(arr('unsigned char', 'pic_%s_a' % nm, grey))
            out += ['static const struct art_pic pic_%s = { %d, %d, 0, pic_%s_a };' % (nm, w, h, nm), '']
out += ['#endif /* LCD */', '', '#endif /* IPAIR_ART_H */', '']
open(sys.argv[1], 'w').write('\n'.join(out))
