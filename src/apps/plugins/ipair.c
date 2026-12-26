/***************************************************************************
 *             __________               __   ___.
 *   Open      \______   \ ____   ____ |  | _\_ |__   _______  ___
 *   Source     |       _//  _ \_/ ___\|  |/ /| __ \ /  _ \  \/  /
 *   Jukebox    |    |   (  <_> )  \___|    < | \_\ (  <_> > <  <
 *   Firmware   |____|_  /\____/ \___  >__|_ \|___  /\____/__/\_ \
 *                     \/            \/     \/    \/            \/
 *
 * iPair - companion app for the iPair and iPair Pro Bluetooth adapters.
 *
 * Talks to the adapter over the PLAB iAP channel (lingo 0x50), see
 * apps/iap/iap-plab.h and PROTOCOL_ROCKBOX.md: find, connect and forget
 * devices, sound styles, 5 band equalizer, fuller sound, auto off.
 *
 * All files in this archive are subject to the GNU General Public License.
 * See the file COPYING in the source tree root for full license agreement.
 *
 * This software is distributed on an "AS IS" basis, WITHOUT WARRANTY OF ANY
 * KIND, either express or implied.
 *
 ****************************************************************************/
#include "plugin.h"
#include "ipair_art.h"
#include "ipair_lang.h"

#define APP_VERSION     "2.4"
#define PROTO_VER       3

/* Requests (iPod -> iPair), the reply is CMD | 0x80 */
#define CMD_HELLO       0x01
#define CMD_GET_STATUS  0x02
#define CMD_GET_SAVED   0x03
#define CMD_SCAN_START  0x04
#define CMD_SCAN_STOP   0x05
#define CMD_PAIR        0x06
#define CMD_CONNECT     0x07
#define CMD_DISCONNECT  0x08
#define CMD_FORGET      0x09
#define CMD_SET_AUTOOFF 0x0C
#define CMD_GET_SOUND   0x10    /* v3 */
#define CMD_SET_SOUND   0x11    /* v3 */
#define CMD_RESET_SOUND 0x12    /* v3 */
#define CMD_REPLY       0x80

/* Events (iPair -> iPod) */
#define EV_CONN_STATE   0xC0
#define EV_SCAN_RESULT  0xC1
#define EV_SCAN_DONE    0xC2
#define EV_SAVED_CHANGED 0xC3
#define EV_SOUND_CHANGED 0xC5   /* v3 */

/* HELLO reply: caps and model */
#define CAP_SOUND       0x02
#define MODEL_PRO       2

/* Reply status */
#define ST_OK           0x00
#define ST_BUSY         0x01
#define ST_BAD_PARAM    0x02
#define ST_FAILED       0x03
#define ST_UNSUPPORTED  0x04
#define ST_TIMEOUT      (-1)
#define ST_NOLINK       (-2)

/* Connection states */
#define CONN_IDLE       0
#define CONN_CONNECTING 1
#define CONN_CONNECTED  2
#define CONN_FAILED     3
#define CONN_SCANNING   4

/* Device kinds */
#define KIND_UNKNOWN    0
#define KIND_HEADPHONES 1
#define KIND_SPEAKER    2
#define KIND_CAR        3

#define MSG_MAX         64
#define NAME_LEN        33      /* 32 bytes UTF-8 + NUL */
#define MAX_DEV         16
#define REPLY_TIMEOUT   (HZ*6/10)
#define REPLY_TRIES     3
#define CONNECT_TIMEOUT (HZ*25)
#define POLL_TICKS      (HZ/10)
#define STATUS_TICKS    (HZ*3)

#define AUTO_OFF_MAX    30      /* minutes */
#define BANDS           5
#define GAIN_MAX        24      /* 12 dB, in 0.5 dB steps */
#define FULLER_MAX      24

#ifndef ABS
#define ABS(x)          ((x) < 0 ? -(x) : (x))
#endif

struct device {
    unsigned char mac[6];
    unsigned char kind;
    signed char rssi;           /* search results */
    char name[NAME_LEN];
};

/* What the iPair told us */
static struct {
    int  proto;
    char fw[16];
    int  caps;
    int  model;
    int  conn;
    int  codec;                 /* 0 SBC, 1 SBC XQ, 0xFF not streaming */
    int  bitpool;
    int  auto_off;              /* seconds, 0 = never */
    int  kind;                  /* of the connected device */
    unsigned char mac[6];
    char name[NAME_LEN];
} pair;

struct sound {
    bool on;
    int  freq[BANDS];
    int  gain[BANDS];           /* 0.5 dB steps */
    bool fuller;
    int  fuller_db;             /* 0.5 dB steps */
};
static struct sound snd;

static struct device saved[MAX_DEV];
static int nsaved;
static struct device found[MAX_DEV];
static int nfound;
static bool scan_done;

/* Set by events, cleared by whoever acts on them */
static bool conn_changed, found_changed, saved_changed, sound_changed;

static unsigned char seq;
/* The plugin runs with or without an iPair. online: it answered and its
 * state is loaded. gone/arrived: it left or came while a screen was open;
 * screens close on them and main_screen() deals with it. */
static bool online, gone, arrived;
static bool usb_connected;
static long next_try;           /* when to try the iPair again */
static long next_status;
#ifdef HAVE_LCD_COLOR
static bool dark;               /* colours, see set_palette() */
#endif

#define HAS_SOUND   (pair.caps & CAP_SOUND)

/* The texts, in the language that Rockbox is set to */
static const char * const *texts = text_en;
#define T(id)       (texts[id])

static const char *model_name(void)
{
    return pair.model == MODEL_PRO ? "iPair Pro" : "iPair";
}

/* ---------------------------------------------------------------------
 * Messages
 * ------------------------------------------------------------------- */

/* Read a NUL terminated string at buf[*pos], at most len bytes */
static void get_str(const unsigned char *buf, int len, int *pos,
                    char *dst, size_t size)
{
    size_t n = 0;

    while (*pos < len && buf[*pos])
    {
        if (n + 1 < size)
            dst[n++] = buf[*pos];
        (*pos)++;
    }
    if (*pos < len)
        (*pos)++;       /* the NUL */
    dst[n] = '\0';
}

static bool mac_equal(const unsigned char *a, const unsigned char *b)
{
    return !rb->memcmp(a, b, 6);
}

/* A display name: the device name, or its address */
static const char *dev_name(const struct device *d)
{
    static char buf[24];
    const unsigned char *m = d->mac;

    if (d->name[0])
        return d->name;
    rb->snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
                 m[0], m[1], m[2], m[3], m[4], m[5]);
    return buf;
}

/* Bluetooth Class of Device: major class Audio/Video and its minor class */
static int kind_from_cod(unsigned long cod)
{
    if (((cod >> 8) & 0x1f) != 0x04)
        return KIND_UNKNOWN;
    switch ((cod >> 2) & 0x3f)
    {
    case 0x01: case 0x02: case 0x06:    /* headset, hands-free, headphones */
        return KIND_HEADPHONES;
    case 0x05: case 0x07: case 0x0a:    /* loudspeaker, portable, HiFi */
        return KIND_SPEAKER;
    case 0x08:                          /* car audio */
        return KIND_CAR;
    }
    return KIND_UNKNOWN;
}

static void handle_event(const unsigned char *m, int len)
{
    int pos;

    switch (m[0])
    {
    case EV_CONN_STATE:         /* cmd seq conn kind mac[6] name */
        if (len < 10)
            return;
        pair.conn = m[2];
        pair.kind = m[3];
        rb->memcpy(pair.mac, m + 4, 6);
        pos = 10;
        get_str(m, len, &pos, pair.name, sizeof(pair.name));
        conn_changed = true;
        break;

    case EV_SCAN_RESULT:        /* cmd seq mac[6] rssi cod[3] name */
    {
        struct device *d = NULL;
        int i;

        if (len < 12)
            return;
        for (i = 0; i < nfound; i++)
            if (mac_equal(found[i].mac, m + 2))
                d = &found[i];
        if (!d)
        {
            if (nfound >= MAX_DEV)
                return;
            d = &found[nfound++];
            rb->memset(d, 0, sizeof(*d));
            rb->memcpy(d->mac, m + 2, 6);
        }
        d->rssi = (signed char)m[8];
        d->kind = kind_from_cod((m[9] << 16) | (m[10] << 8) | m[11]);
        pos = 12;
        get_str(m, len, &pos, d->name, sizeof(d->name));
        found_changed = true;
        break;
    }

    case EV_SCAN_DONE:
        scan_done = true;
        found_changed = true;
        break;

    case EV_SAVED_CHANGED:
        saved_changed = true;
        break;

    case EV_SOUND_CHANGED:
        sound_changed = true;
        break;

    default:
        /* a late reply to a request we gave up on */
        break;
    }
}

static void poll_events(void)
{
    unsigned char m[MSG_MAX];
    int len;

    while ((len = rb->iap_plab_recv(m, sizeof(m))) > 0)
        if (len >= 2)
            handle_event(m, len);
}

/* Send a request and wait for its reply. Returns the reply status, or
 * ST_TIMEOUT / ST_NOLINK. The reply data after the status byte goes to
 * out. Events that arrive meanwhile are handled. */
static int request(unsigned char cmd, const void *data, int len,
                   unsigned char *out, int outsize, int *outlen)
{
    unsigned char pkt[MSG_MAX], m[MSG_MAX];
    int tries, n;

    if (len > MSG_MAX - 2)
        return ST_BAD_PARAM;

    if (++seq == 0 || seq == 0xFF)    /* 0xFF: the core's keepalive */
        seq = 1;
    pkt[0] = cmd;
    pkt[1] = seq;
    if (len)
        rb->memcpy(pkt + 2, data, len);

    for (tries = 0; tries < REPLY_TRIES; tries++)
    {
        long end;
        int r = rb->iap_plab_send(pkt, len + 2);

        if (r == -2)
            return ST_NOLINK;
        if (r < 0)
        {
            rb->sleep(HZ/20);   /* TX queue full, let it drain */
            continue;
        }

        end = *rb->current_tick + REPLY_TIMEOUT;
        while (TIME_BEFORE(*rb->current_tick, end))
        {
            while ((n = rb->iap_plab_recv(m, sizeof(m))) > 0)
            {
                if (n >= 3 && m[0] == (cmd | CMD_REPLY) && m[1] == seq)
                {
                    if (out && outlen)
                    {
                        *outlen = MIN(n - 3, outsize);
                        rb->memcpy(out, m + 3, *outlen);
                    }
                    return m[2];
                }
                if (n >= 2)
                    handle_event(m, n);
            }
            rb->sleep(1);
        }
    }
    return ST_TIMEOUT;
}

/* A request without reply data */
static int command(unsigned char cmd, const void *data, int len)
{
    return request(cmd, data, len, NULL, 0, NULL);
}

static bool load_hello(void)
{
    unsigned char out[MSG_MAX], ver = PROTO_VER;
    int n = 0, pos = 1;

    if (request(CMD_HELLO, &ver, 1, out, sizeof(out), &n) != ST_OK || n < 1)
        return false;
    pair.proto = out[0];
    get_str(out, n, &pos, pair.fw, sizeof(pair.fw));
    pair.caps = (pos < n) ? out[pos++] : 0;
    pair.model = (pos < n) ? out[pos] : 0;
    if (pair.proto < 3)     /* bit 1 and the model came with v3 */
    {
        pair.caps &= ~CAP_SOUND;
        pair.model = 0;
    }
    return true;
}

static bool load_status(void)
{
    unsigned char out[MSG_MAX];
    int n = 0, pos = 15;

    next_status = *rb->current_tick + STATUS_TICKS;
    if (request(CMD_GET_STATUS, NULL, 0, out, sizeof(out), &n) != ST_OK
        || n < 15)
        return false;
    if (pair.conn != out[0] || pair.codec != out[1])
        conn_changed = true;
    pair.conn     = out[0];
    pair.codec    = out[1];
    pair.bitpool  = out[2];
    pair.auto_off = (out[5] << 8) | out[6];
    pair.kind     = out[8];
    rb->memcpy(pair.mac, out + 9, 6);
    get_str(out, n, &pos, pair.name, sizeof(pair.name));
    return true;
}

static void load_saved(void)
{
    unsigned char out[MSG_MAX];
    int i, total = 1, n, pos;

    saved_changed = false;
    nsaved = 0;
    for (i = 0; i < total && i < MAX_DEV; i++)
    {
        /* reply: total index flags kind mac[6] name */
        unsigned char idx = i;
        struct device *d = &saved[nsaved];

        n = 0;
        if (request(CMD_GET_SAVED, &idx, 1, out, sizeof(out), &n) != ST_OK)
            return;
        total = n ? out[0] : 0;
        if (total == 0 || n < 10)
            return;
        d->kind = out[3];
        rb->memcpy(d->mac, out + 4, 6);
        pos = 10;
        get_str(out, n, &pos, d->name, sizeof(d->name));
        nsaved++;
    }
}

/* The sound block: on, bands, bands * (freq hi, freq lo, gain), fuller,
 * fuller_db. Gains are in 0.5 dB steps. */
#define SOUND_BLOCK     (2 + 3*BANDS + 2)

static bool read_sound(const unsigned char *b, int n)
{
    int i;

    if (n < SOUND_BLOCK || b[1] != BANDS)
        return false;
    snd.on = b[0];
    for (i = 0; i < BANDS; i++)
    {
        snd.freq[i] = (b[2 + 3*i] << 8) | b[3 + 3*i];
        snd.gain[i] = (signed char)b[4 + 3*i];
    }
    snd.fuller = b[2 + 3*BANDS];
    snd.fuller_db = b[3 + 3*BANDS];
    return true;
}

static bool load_sound(int cmd)
{
    unsigned char out[MSG_MAX];
    int n = 0;

    sound_changed = false;
    return request(cmd, NULL, 0, out, sizeof(out), &n) == ST_OK
           && read_sound(out, n);
}

/* The iPair applies it at once and saves it by itself */
static int send_sound(void)
{
    unsigned char b[SOUND_BLOCK], out[MSG_MAX];
    int i, st, n = 0;

    b[0] = snd.on;
    b[1] = BANDS;
    for (i = 0; i < BANDS; i++)
    {
        b[2 + 3*i] = snd.freq[i] >> 8;
        b[3 + 3*i] = snd.freq[i] & 0xFF;
        b[4 + 3*i] = (unsigned char)snd.gain[i];
    }
    b[2 + 3*BANDS] = snd.fuller;
    b[3 + 3*BANDS] = snd.fuller_db;
    st = request(CMD_SET_SOUND, b, sizeof(b), out, sizeof(out), &n);
    if (st == ST_OK)
        sound_changed = false;
    return st;
}

static bool is_connected(const unsigned char *mac)
{
    return pair.conn == CONN_CONNECTED && mac_equal(pair.mac, mac);
}

/* ---------------------------------------------------------------------
 * Sound styles, the same as in the iPair app
 * ------------------------------------------------------------------- */

static const int default_freq[BANDS] = { 80, 250, 1000, 4000, 10000 };

static const struct style {
    int name;                   /* S_COUNT: "Rock", the same everywhere */
    signed char gain[BANDS];
} styles[] = {
    { S_ORIGINAL,     {  0,  0,  0,  0,  0 } },
    { S_MORE_BASS,    { 12,  7,  0,  0,  1 } },
    { S_CLEAR_VOCALS, { -4, -1,  6,  5,  1 } },
    { S_COUNT,        {  8,  3, -2,  4,  8 } },
    { S_CLASSICAL,    {  5,  1,  0,  2,  6 } },
};
#define NSTYLES ((int)ARRAYLEN(styles))

static const char *style_name(int i)
{
    if (i < 0)
        return T(S_CUSTOM);
    return styles[i].name == S_COUNT ? "Rock" : T(styles[i].name);
}

/* Which style the sound is now, -1 for none of them */
static int current_style(void)
{
    int s, i;

    if (!snd.on)
        return 0;
    for (i = 0; i < BANDS; i++)
        if (ABS(snd.freq[i] - default_freq[i]) * 50 > default_freq[i])
            return -1;
    for (s = 0; s < NSTYLES; s++)
    {
        for (i = 0; i < BANDS && snd.gain[i] == styles[s].gain[i]; i++) ;
        if (i == BANDS)
            return s;
    }
    return -1;
}

static void apply_style(int s)
{
    int i;

    snd.on = true;
    for (i = 0; i < BANDS; i++)
    {
        snd.gain[i] = styles[s].gain[i];
        snd.freq[i] = default_freq[i];
    }
}

/* ---------------------------------------------------------------------
 * Drawing. The plugin draws the whole screen itself with flat colours,
 * so whatever is drawn knows its background and edges can be smooth.
 * All text is in the font that Rockbox is set to, so the sizes below are
 * only what looks good with the font of the standard theme: measure()
 * makes room for larger ones.
 * ------------------------------------------------------------------- */

#if LCD_WIDTH >= 320
#define STRIP_H     20          /* time and battery */
#define HEAD_H      91          /* name and picture, with the strip */
#define BAND_H      46          /* what it is connected to */
#define ROW_H       34
#define PAD         12
#define RADIUS      7
#define SPACE       8           /* least space around text in a box */
#define GAP         5           /* between the parts of the sound screen */
#define TRK_W       34
#elif LCD_WIDTH >= 220
#define STRIP_H     15
#define HEAD_H      62
#define BAND_H      36
#define ROW_H       26
#define PAD         8
#define RADIUS      5
#define SPACE       6
#define GAP         4
#define TRK_W       24
#elif LCD_DEPTH >= 16           /* nano 1G/2G, 176x132 */
#define STRIP_H     13
#define HEAD_H      44
#define BAND_H      31
#define ROW_H       19
#define PAD         6
#define RADIUS      4
#define SPACE       4
#define GAP         2
#define TRK_W       20
#elif LCD_WIDTH >= 160          /* 4G, 160x128 */
#define STRIP_H     15
#define BAND_H      36
#define ROW_H       25
#define PAD         4
#define RADIUS      3
#define SPACE       3
#define GAP         2
#define TRK_W       18
#else                           /* mini, 138x110 */
#define STRIP_H     14
#define BAND_H      32
#define ROW_H       21
#define PAD         3
#define RADIUS      3
#define SPACE       3
#define GAP         1
#define TRK_W       15
#endif

static int font_h;              /* of the font that Rockbox is set to */
static int strip_h, head_h, band_h, title_h, row_h;
static bool band_2_lines;
#ifdef HAVE_LCD_COLOR
static bool show_picture;       /* there is room for it on the first screen */
#endif

static void measure(void)
{
    font_h = rb->font_get(FONT_UI)->height;
    strip_h = MAX(STRIP_H, font_h + 2);
    title_h = font_h + 2*SPACE - 2;
    row_h = MAX(font_h, ICON_S) + SPACE/2;
    band_2_lines = strip_h + 2*font_h + SPACE + 2*row_h <= LCD_HEIGHT;
    if (band_2_lines)
        band_h = MAX(BAND_H, 2*font_h + SPACE);
    else
        band_h = MAX(ICON_L, font_h) + 2;
    /* three rows on the first screen, if they fit */
    row_h = MAX(row_h, MIN(ROW_H, (LCD_HEIGHT - strip_h - band_h) / 3));
    head_h = strip_h;
#ifdef HAVE_LCD_COLOR
    {
        int room = LCD_HEIGHT - band_h - 3*row_h;
        int need = MAX(strip_h + 2*font_h + 2, pic_std.h + SPACE);

        show_picture = room >= need;
        if (show_picture)
            head_h = MIN(room, MAX(HEAD_H, need));
    }
#endif
}

static struct {
    unsigned bg, soft, ring, line, ink, mut;    /* page */
    unsigned blue, onblue, tint, bad;           /* accents */
    unsigned head;                              /* behind the picture */
    unsigned play, onplay, wait, onwait, off;   /* the state band */
    unsigned sel, onsel, sel2;                  /* selected row */
} pal;

#ifdef HAVE_LCD_COLOR
#define HEX(c) LCD_RGBPACK(((c) >> 16) & 0xff, ((c) >> 8) & 0xff, (c) & 0xff)

static void set_palette(void)
{
    pal.bg    = dark ? HEX(0x14161B) : HEX(0xFFFFFF);
    pal.soft  = dark ? HEX(0x22252D) : HEX(0xECF1F5);
    pal.ring  = dark ? HEX(0x2B2F39) : HEX(0xE4EAEC);
    pal.line  = dark ? HEX(0x3A3F4B) : HEX(0xDADDE4);
    pal.ink   = dark ? HEX(0xF3F4F7) : HEX(0x12151C);
    pal.mut   = dark ? HEX(0xA6ADBC) : HEX(0x5C6373);
    pal.blue  = dark ? HEX(0x6E95FF) : HEX(0x1F55E6);
    pal.onblue = dark ? HEX(0x14161B) : HEX(0xFFFFFF);
    pal.tint  = dark ? HEX(0x22315F) : HEX(0xE4EBFF);
    pal.bad   = dark ? HEX(0xFF8E88) : HEX(0xC22A2A);
    pal.head  = dark ? HEX(0x343946) : HEX(0xDCE0E8);
    pal.play  = HEX(0x1F55E6);
    pal.onplay = HEX(0xFFFFFF);
    pal.wait  = HEX(0xFFBE2E);
    pal.onwait = HEX(0x12151C);
    pal.off   = dark ? HEX(0x4A5060) : HEX(0xC9D2DB);
    pal.sel   = HEX(0x1F55E6);
    pal.onsel = HEX(0xFFFFFF);
    pal.sel2  = HEX(0xD3DEFF);
}
#else
/* The two greys are hard to tell from black and white on these screens, so
 * text is always black on white or white on black. Grey is only for lines. */
static void set_palette(void)
{
    pal.bg = pal.soft = pal.onblue = pal.onplay = pal.onsel = LCD_WHITE;
    pal.head = pal.sel2 = pal.wait = pal.off = pal.tint = LCD_WHITE;
    pal.ring = pal.line = LCD_DARKGRAY;
    pal.ink = pal.blue = pal.bad = pal.play = pal.onwait = LCD_BLACK;
    pal.sel = pal.mut = LCD_BLACK;
}
#endif

static void colours(unsigned fg, unsigned bg)
{
    rb->lcd_set_foreground(fg);
    rb->lcd_set_background(bg);
}

static void box(int x, int y, int w, int h, unsigned c)
{
    rb->lcd_set_foreground(c);
    rb->lcd_fillrect(x, y, w, h);
}

#ifdef HAVE_LCD_COLOR
/* a: 0 (bg) .. 15 (fg) */
static unsigned mix(unsigned fg, unsigned bg, int a)
{
    int b = 15 - a;
    return LCD_RGBPACK((RGB_UNPACK_RED(fg)*a + RGB_UNPACK_RED(bg)*b) / 15,
                       (RGB_UNPACK_GREEN(fg)*a + RGB_UNPACK_GREEN(bg)*b) / 15,
                       (RGB_UNPACK_BLUE(fg)*a + RGB_UNPACK_BLUE(bg)*b) / 15);
}
#endif

static void dot(int x, int y, unsigned fg, unsigned bg, int a)
{
    if (a <= 0)
        return;
#ifdef HAVE_LCD_COLOR
    rb->lcd_set_foreground(a >= 15 ? fg : mix(fg, bg, a));
#else
    (void)bg;
    if (a < 8)
        return;
    rb->lcd_set_foreground(fg);
#endif
    rb->lcd_drawpixel(x, y);
}

/* A filled box with round corners */
static void rbox(int x, int y, int w, int h, int r, unsigned c, unsigned bg)
{
    int cx, cy, sx, sy;

    r = MIN(r, MIN(w, h) / 2);
    box(x + r, y, w - 2*r, h, c);
    box(x, y + r, r, h - 2*r, c);
    box(x + w - r, y + r, r, h - 2*r, c);
    for (cy = 0; cy < r; cy++)
        for (cx = 0; cx < r; cx++)
        {
            /* how much of the pixel is inside, from 4x4 samples */
            int in = 0;
            for (sy = 1; sy < 8; sy += 2)
                for (sx = 1; sx < 8; sx += 2)
                {
                    int dx = 8*(r - cx) - sx, dy = 8*(r - cy) - sy;
                    in += dx*dx + dy*dy <= 64*r*r;
                }
            in = in * 15 / 16;
            dot(x + cx, y + cy, c, bg, in);
            dot(x + w - 1 - cx, y + cy, c, bg, in);
            dot(x + cx, y + h - 1 - cy, c, bg, in);
            dot(x + w - 1 - cx, y + h - 1 - cy, c, bg, in);
        }
}

/* A box for something that is not selected: tinted, or only its outline
 * where there are no colours */
static void quiet_box(int x, int y, int w, int h, int r, unsigned c,
                      unsigned bg)
{
#ifdef HAVE_LCD_COLOR
    rbox(x, y, w, h, r, c, bg);
#else
    (void)c;
    rbox(x, y, w, h, r, pal.ink, bg);
    rbox(x + 1, y + 1, w - 2, h - 2, r - 1, bg, pal.ink);
#endif
}

static void draw_icon(const unsigned char * const *set, int id, int size,
                      int x, int y, unsigned c, unsigned bg)
{
    const unsigned char *p;
    int i;

    if (id < 0 || !(p = set[id]))
        return;
    for (i = 0; i < size*size; i++)
        dot(x + i % size, y + i / size, c, bg,
            (i & 1) ? p[i/2] & 15 : p[i/2] >> 4);
}
#define icon_s(id, x, y, c, bg) draw_icon(icons_s, id, ICON_S, x, y, c, bg)
#define icon_l(id, x, y, c, bg) draw_icon(icons_l, id, ICON_L, x, y, c, bg)

static void picture(const struct art_pic *p, int x, int y, unsigned bg)
{
    int i, j;

#ifdef HAVE_LCD_COLOR
    static fb_data line[LCD_WIDTH];
    int n = 0;

    for (j = 0; j < p->h; j++)
    {
        for (i = 0; i < p->w; i++, n++)
        {
            unsigned c = p->rgb[n];
            int a = (n & 1) ? p->a[n/2] & 15 : p->a[n/2] >> 4;
            unsigned px = LCD_RGBPACK((c >> 8) & 0xf8, (c >> 3) & 0xfc,
                                      (c << 3) & 0xf8);
            line[i] = FB_SCALARPACK(a >= 15 ? px : mix(px, bg, a));
        }
        rb->lcd_bitmap(line, x, y + j, p->w, 1);
    }
#else
    static const unsigned grey[] = {
        LCD_BLACK, LCD_DARKGRAY, LCD_LIGHTGRAY, LCD_WHITE
    };
    (void)bg;
    for (j = 0; j < p->h; j++)
        for (i = 0; i < p->w; i++)
        {
            int c = p->a[j*p->w + i];
            if (c & 0x80)
            {
                rb->lcd_set_foreground(grey[c & 3]);
                rb->lcd_drawpixel(x + i, y + j);
            }
        }
#endif
}

/* Some fonts of Rockbox, the one of the standard theme for small screens
 * too, have all Vietnamese letters but those with a hook above. A letter
 * without its hook is easier to read than a box. */
static const struct {
    unsigned short hook, plain[2];              /* small, capital */
} hooks[] = {
    { 0x1EA3, { 'a',   'A'   } }, { 0x1EA9, { 0xE2,  0xC2  } },
    { 0x1EB3, { 0x103, 0x102 } }, { 0x1EBB, { 'e',   'E'   } },
    { 0x1EC3, { 0xEA,  0xCA  } }, { 0x1EC9, { 'i',   'I'   } },
    { 0x1ECF, { 'o',   'O'   } }, { 0x1ED5, { 0xF4,  0xD4  } },
    { 0x1EDF, { 0x1A1, 0x1A0 } }, { 0x1EE7, { 'u',   'U'   } },
    { 0x1EED, { 0x1B0, 0x1AF } }, { 0x1EF7, { 'y',   'Y'   } },
};
static bool no_hooks;

/* A character that is not in the font looks like its default one */
static bool in_font(ucschar_t c)
{
    static unsigned char bits[1024];
    struct font *f = rb->font_get(FONT_UI);
    int w = rb->font_get_width(f, f->defaultchar);
    int size = f->depth ? (w*f->height + 1) / 2 : w*((f->height + 7) / 8);

    if (c < f->firstchar || c >= f->firstchar + f->size)
        return false;
    if (rb->font_get_width(f, c) != w)
        return true;
    size = MIN(size, (int)sizeof(bits));
    rb->memcpy(bits, rb->font_get_bits(f, f->defaultchar), size);
    return rb->memcmp(bits, rb->font_get_bits(f, c), size) != 0;
}

/* The text as the font can show it */
static const char *readable(const char *s)
{
    static char buf[256];
    char *p = buf;

    if (!no_hooks)
        return s;
    while (*s && p < buf + sizeof(buf) - 5)
    {
        ucschar_t c;
        unsigned i;

        s = (const char *)rb->utf8decode((const unsigned char *)s, &c);
        for (i = 0; (c | 1) != hooks[i].hook && ++i < ARRAYLEN(hooks); ) ;
        if (i < ARRAYLEN(hooks))        /* capitals are the even ones */
            c = hooks[i].plain[!(c & 1)];
        p = (char *)rb->utf8encode(c, (unsigned char *)p);
    }
    *p = '\0';
    return buf;
}

static int text_width(const char *s)
{
    int w, h;

    rb->font_getstringsize((const unsigned char *)readable(s), &w, &h, FONT_UI);
    return w;
}

/* Length of the UTF-8 string that fits in width */
static int fit(const char *s, int len, int width)
{
    static char buf[128];

    len = MIN(len, (int)sizeof(buf) - 1);
    while (len > 0)
    {
        rb->memcpy(buf, s, len);
        buf[len] = '\0';
        if (text_width(buf) <= width)
            break;
        do
            len--;
        while (len > 0 && (s[len] & 0xc0) == 0x80);
    }
    return len;
}

enum { LEFT = 0, CENTRE, RIGHT };

/* Text over what is there. c on bg gives the colours of smooth edges. */
static void put(int x, int y, const char *s, unsigned c, unsigned bg)
{
    colours(c, bg);
    rb->lcd_set_drawmode(DRMODE_FG);
    rb->lcd_putsxy(x, y, (const unsigned char *)readable(s));
    rb->lcd_set_drawmode(DRMODE_SOLID);
}

/* One line of text at y in the box x..x+w. Too long: cut with "..." */
static void text(int x, int y, int w, const char *s,
                 unsigned c, unsigned bg, int align)
{
    static char buf[128];
    int tw = text_width(s);

    if (w <= 0)
        return;
    rb->strlcpy(buf, s, sizeof(buf));
    if (tw > w)
    {
        int n = fit(buf, rb->strlen(buf), w - text_width("..."));
        rb->strlcpy(buf + n, "...", sizeof(buf) - n);
        tw = text_width(buf);
    }
    if (align != LEFT)
        x += (align == RIGHT) ? w - tw : (w - tw) / 2;
    put(x, y, buf, c, bg);
}

/* Text centred on the height h */
static void textv(int x, int y, int w, int h, const char *s,
                  unsigned c, unsigned bg, int align)
{
    text(x, y + (h - font_h + 1) / 2, w, s, c, bg, align);
}

/* Text on up to max lines, broken at spaces and '\n'. Returns the y below
 * it. draw false: only measure. */
static int paragraph(int x, int y, int w, const char *s, unsigned c,
                     unsigned bg, int align, int max, bool draw)
{
    static char line[128];

    while (*s && max-- > 0)
    {
        const char *nl = rb->strchr(s, '\n');
        int len = nl ? nl - s : (int)rb->strlen(s);
        int n = max ? fit(s, len, w) : len;

        if (n < len)
        {
            int k = n;
            while (k > 0 && s[k] != ' ')
                k--;
            if (k > 0)
                n = k;
        }
        if (draw)
        {
            rb->strlcpy(line, s, MIN(n + 1, (int)sizeof(line)));
            text(x, y, w, line, c, bg, align);
        }
        y += font_h;
        s += n;
        while (*s == ' ' || *s == '\n')
            s++;
    }
    return y;
}

static void chevron(int x, int y, int size, unsigned c, unsigned bg)
{
    int i;
    for (i = 0; i <= 2*size; i++)
    {
        int d = i <= size ? i : 2*size - i;
        dot(x + d, y - size + i, c, bg, 15);
        dot(x + d + 1, y - size + i, c, bg, LCD_WIDTH >= 220 ? 15 : 0);
    }
}

#define BATTERY_H   (LCD_WIDTH >= 320 ? 12 : LCD_WIDTH >= 220 ? 9 : 8)

/* As high as the strip of the standard theme needs, twice as wide */
static void battery(int right, int y, int h, unsigned c, unsigned bg)
{
    int level = rb->battery_level();
    int bh = BATTERY_H, bw = bh * 2, x = right - bw - 2, in;

    y += (h - bh) / 2;
    rbox(x, y, bw, bh, bh >= 8 ? 2 : 1, c, bg);
    box(x + bw, y + bh/3, 2, bh - 2*(bh/3), c);
    box(x + 1, y + 1, bw - 2, bh - 2, bg);
    in = (bw - 4) * MAX(0, MIN(level, 100)) / 100;
    if (in > 0)
        box(x + 2, y + 2, in, bh - 4,
            level <= 15 && !rb->charging_state() ? pal.bad : c);
}

static void clock_text(char *buf, size_t size)
{
    struct tm *t = rb->get_time();
    int h = t->tm_hour;

    if (rb->global_settings->timeformat == 1)
        h = (h + 11) % 12 + 1;
    rb->snprintf(buf, size, "%d:%02d", h, t->tm_min);
}

/* The bar at the top of every screen but the first */
static void title_bar(const char *title)
{
    const char *m = model_name();
    int cw = text_width(m) + 2*RADIUS + 2;

    box(0, 0, LCD_WIDTH, LCD_HEIGHT, pal.bg);
    if (text_width(title) + cw + 3*PAD > LCD_WIDTH)
        cw = -PAD;              /* no room for the model */
#ifdef HAVE_LCD_COLOR
    if (cw > 0)
    {
        int ch = font_h + SPACE/2, y = (title_h - ch) / 2;

        rbox(LCD_WIDTH - PAD - cw, y, cw, ch, RADIUS, pal.tint, pal.bg);
        textv(LCD_WIDTH - PAD - cw, y, cw, ch, m, pal.blue, pal.tint, CENTRE);
    }
#else
    if (cw > 0)
        textv(LCD_WIDTH - PAD - cw, 0, cw, title_h - 2, m, pal.mut, pal.bg,
              RIGHT);
    box(0, title_h - 2, LCD_WIDTH, 1, pal.ink);
#endif
    textv(PAD, 0, LCD_WIDTH - 3*PAD - cw, title_h - (LCD_DEPTH < 16 ? 2 : 0),
          title, pal.ink, pal.bg, LEFT);
}

/* A coloured box with a big icon and two lines of text. With a large font
 * there is only room for one of them, first tells which. */
static void band(int y, unsigned bg, unsigned fg, int icon, const char *l1,
                 const char *l2, bool first)
{
    int x = PAD, w = LCD_WIDTH - 3*PAD - ICON_L;

    box(0, y, LCD_WIDTH, band_h, bg);
#ifndef HAVE_LCD_COLOR
    box(0, y + band_h - 1, LCD_WIDTH, 1, pal.ink);
#endif
    icon_l(icon, x, y + (band_h - ICON_L) / 2, fg, bg);
    x += ICON_L + PAD;
    if (band_2_lines)
    {
        int ty = y + (band_h - 2*font_h + 1) / 2;
#ifdef HAVE_LCD_COLOR
        text(x, ty, w, l1, mix(fg, bg, 12), bg, LEFT);
#else
        text(x, ty, w, l1, fg, bg, LEFT);
#endif
        text(x, ty + font_h, w, l2, fg, bg, LEFT);
    }
    else
        textv(x, y, w, band_h, first ? l1 : l2, fg, bg, LEFT);
}

static int kind_icon(int kind)
{
    switch (kind)
    {
    case KIND_HEADPHONES: return IC_PHONES;
    case KIND_SPEAKER:    return IC_SPEAKER;
    case KIND_CAR:        return IC_CAR;
    }
    return IC_BT;
}

static const char *your_device(void)
{
    return pair.name[0] ? pair.name : T(S_YOUR_DEVICE);
}

/* What the iPair is doing now */
static void state_band(int y)
{
    bool playing = pair.codec != 0xFF
                   && rb->audio_status() == AUDIO_STATUS_PLAY;

    switch (pair.conn)
    {
    case CONN_CONNECTED:
        band(y, pal.play, pal.onplay, kind_icon(pair.kind),
             playing ? T(S_PLAYING_ON) : T(S_CONNECTED_TO), your_device(),
             false);
        break;
    case CONN_CONNECTING:
        band(y, pal.wait, pal.onwait, kind_icon(pair.kind),
             T(S_CONNECTING_TO), your_device(), true);
        break;
    case CONN_SCANNING:
        band(y, pal.wait, pal.onwait, IC_BT, "Bluetooth", T(S_SEARCHING),
             false);
        break;
    default:
        band(y, pal.off, pal.ink, nsaved ? kind_icon(saved[0].kind) : IC_BT,
             T(S_NOT_CONNECTED), nsaved ? dev_name(&saved[0]) : T(S_NO_DEVICE),
             true);
        break;
    }
}

/* ---------------------------------------------------------------------
 * Keys
 * ------------------------------------------------------------------- */

enum {
    K_NONE = LAST_ACTION_PLACEHOLDER + 1,
    K_PREV, K_NEXT, K_LEFT, K_RIGHT, K_OK, K_HOLD, K_BACK, K_PLAY,
    K_CLOSE,        /* USB, or the iPair came or went: leave the screen */
};

static const struct button_mapping keys[] = {
    { K_PREV,  BUTTON_SCROLL_BACK,                BUTTON_NONE },
    { K_PREV,  BUTTON_SCROLL_BACK|BUTTON_REPEAT,  BUTTON_NONE },
    { K_NEXT,  BUTTON_SCROLL_FWD,                 BUTTON_NONE },
    { K_NEXT,  BUTTON_SCROLL_FWD|BUTTON_REPEAT,   BUTTON_NONE },
    { K_LEFT,  BUTTON_LEFT,                       BUTTON_NONE },
    { K_RIGHT, BUTTON_RIGHT,                      BUTTON_NONE },
    { K_OK,    BUTTON_SELECT|BUTTON_REL,          BUTTON_SELECT },
    { K_HOLD,  BUTTON_SELECT|BUTTON_REPEAT,       BUTTON_SELECT },
    { K_BACK,  BUTTON_MENU|BUTTON_REL,            BUTTON_MENU },
    { K_PLAY,  BUTTON_PLAY|BUTTON_REL,            BUTTON_PLAY },
    LAST_ITEM_IN_LIST
};

static const struct button_mapping *key_map(int context)
{
    (void)context;
    return keys;
}

static int plain_key(int timeout)
{
    int k = rb->get_custom_action(CONTEXT_PLUGIN, timeout, key_map);

    if (k == K_PLAY)
    {
        int st = rb->audio_status();

        if (st & AUDIO_STATUS_PAUSE)
            rb->audio_resume();
        else if (st & AUDIO_STATUS_PLAY)
            rb->audio_pause();
        return K_NONE;
    }
    if (k >= K_NONE)
        return k;
    if (rb->default_event_handler(k) == SYS_USB_CONNECTED)
    {
        usb_connected = true;
        return K_CLOSE;
    }
    return K_NONE;
}

/* Wait for a key while listening to the iPair */
static int wait_key(int timeout)
{
    int k = plain_key(timeout);

    poll_events();
    if (online && !rb->iap_plab_present())
        gone = true;
    else if (!online && rb->iap_plab_present()
             && TIME_AFTER(*rb->current_tick, next_try))
        arrived = true;
    if (gone || arrived || usb_connected)
        return K_CLOSE;
    return k;
}

#define CLOSING (gone || arrived || usb_connected)

/* ---------------------------------------------------------------------
 * Messages on top of the screen
 * ------------------------------------------------------------------- */

#define POP_W   (LCD_WIDTH * 86 / 100)
#define POP_PAD (LCD_WIDTH >= 320 ? 16 : LCD_WIDTH >= 176 ? 9 : 6)

/* Returns the y for more content below the text */
static int popup(const char *s, int extra_h)
{
    int w = extra_h ? POP_W - 2*POP_PAD
                    : MIN(text_width(s), POP_W - 2*POP_PAD);
    int lines = MAX(1, MIN(5, (LCD_HEIGHT - 4 - 2*POP_PAD - extra_h) / font_h));
    int th = paragraph(0, 0, w, s, 0, 0, CENTRE, lines, false);
    int h = th + 2*POP_PAD + extra_h;
    int pw = w + 2*POP_PAD;
    int x = (LCD_WIDTH - pw) / 2, y = (LCD_HEIGHT - h) / 2;

    rbox(x - 2, y - 2, pw + 4, h + 4, RADIUS + 3, pal.ink, pal.bg);
    rbox(x, y, pw, h, RADIUS + 1, pal.bg, pal.ink);
    return paragraph(x + POP_PAD, y + POP_PAD, w, s, pal.ink, pal.bg, CENTRE,
                     lines, true);
}

/* A message for a while, or until a key */
static void toast(const char *s, int ticks)
{
    long end = *rb->current_tick + ticks;

    popup(s, 0);
    rb->lcd_update();
    while (TIME_BEFORE(*rb->current_tick, end))
    {
        int k = plain_key(HZ/10);

        poll_events();
        if (k != K_NONE)
            break;
    }
}

/* A question with two buttons. The safe answer is selected first. */
static bool confirm(const char *question, const char *yes)
{
    const char *label[2] = { T(S_NO), yes };
    int sel = 0;

    while (!CLOSING)
    {
        int bh = font_h + SPACE;
        int y = popup(question, bh + POP_PAD) + POP_PAD;
        int x = (LCD_WIDTH - POP_W) / 2 + POP_PAD;
        int gap = POP_PAD / 2, room = POP_W - 2*POP_PAD - gap, i;
        int w = room / 2, w0 = text_width(label[0]), w1 = text_width(label[1]);

        if (MAX(w0, w1) > w - 4)        /* the longer one needs more */
            w = (room + w0 - w1) / 2;
        for (i = 0; i < 2; i++)
        {
#ifdef HAVE_LCD_COLOR
            unsigned bg = i == sel ? pal.sel : pal.ring;
#else
            unsigned bg = i == sel ? pal.sel : pal.bg;
#endif

            if (i == sel)
                rbox(x, y, w, bh, RADIUS, bg, pal.bg);
            else
                quiet_box(x, y, w, bh, RADIUS, bg, pal.bg);
            textv(x + 1, y, w - 2, bh, label[i],
                  i == sel ? pal.onsel : pal.ink, bg, CENTRE);
            x += w + gap;
            w = room - w;
        }
        rb->lcd_update();

        switch (wait_key(POLL_TICKS))
        {
        case K_PREV: case K_LEFT:
            sel = 0;
            break;
        case K_NEXT: case K_RIGHT:
            sel = 1;
            break;
        case K_OK:
            return sel == 1;
        case K_BACK: case K_CLOSE:
            return false;
        }
    }
    return false;
}

/* Tell the user why a request failed. Returns true on success. */
static bool check(int status)
{
    const char *s;

    switch (status)
    {
    case ST_OK:
        return true;
    case ST_BUSY:
        s = T(S_BUSY);
        break;
    case ST_UNSUPPORTED:
        s = T(S_NEEDS_SOFTWARE);
        break;
    case ST_TIMEOUT:
    case ST_NOLINK:
        s = T(S_NO_ANSWER);
        break;
    default:
        s = T(S_FAILED);
        break;
    }
    toast(s, HZ*3);
    return false;
}

/* ---------------------------------------------------------------------
 * Lists
 * ------------------------------------------------------------------- */

#define MAX_ROWS    (MAX_DEV + 4)

/* Row flags */
#define R_MORE      1           /* opens another screen */
#define R_BAD       2           /* removes something */
#define R_DIM       4           /* not available */
#define R_SIGNAL    8           /* value is a signal strength */

struct row {
    int icon, id, flags, value;
    char text[NAME_LEN];
    char right[NAME_LEN];
};

struct list {
    struct row rows[MAX_ROWS];
    int n, sel, top;
};

static struct row *add_row(struct list *l, int icon, int id, const char *s,
                           const char *right, int flags)
{
    struct row *r = &l->rows[MIN(l->n, MAX_ROWS - 1)];

    if (l->n < MAX_ROWS)
        l->n++;
    r->icon = icon;
    r->id = id;
    r->flags = flags;
    rb->strlcpy(r->text, s, sizeof(r->text));
    rb->strlcpy(r->right, right ? right : "", sizeof(r->right));
    return r;
}

static void signal_bars(int right, int y, int rssi, unsigned c, unsigned bg,
                        unsigned dim)
{
    int n = rssi >= -55 ? 4 : rssi >= -67 ? 3 : rssi >= -80 ? 2 : 1, i;
    int bw = LCD_WIDTH >= 220 ? 3 : 2, step = bw + 1 + (LCD_WIDTH >= 320);

    (void)bg;
    for (i = 0; i < 4; i++)
    {
        int h = (i + 1) * (LCD_WIDTH >= 320 ? 4 : LCD_WIDTH >= 220 ? 3 : 2) + 1;
#ifndef HAVE_LCD_COLOR
        if (i >= n)         /* only a dot, a grey bar looks like a black one */
        {
            h = 1;
            dim = c;
        }
#endif
        box(right - (4 - i)*step, y - h, bw, h, i < n ? c : dim);
    }
}

/* Rows from y down to the bottom of the screen */
static void draw_list(struct list *l, int y)
{
    int vis = MAX(1, (LCD_HEIGHT - y) / row_h), i;
    int w = LCD_WIDTH - (l->n > vis ? 6 : 0);
    int m = LCD_WIDTH >= 220 ? 4 : 1;           /* around the selection */

    l->sel = MAX(0, MIN(l->sel, l->n - 1));
    if (l->sel < l->top)
        l->top = l->sel;
    if (l->sel >= l->top + vis)
        l->top = l->sel - vis + 1;
    l->top = MAX(0, MIN(l->top, l->n - vis));

    for (i = l->top; i < l->n && i < l->top + vis; i++)
    {
        struct row *r = &l->rows[i];
        int ry = y + (i - l->top)*row_h, x = PAD, end = w - PAD;
        bool hl = i == l->sel;
        unsigned bg = hl ? pal.sel : pal.bg;
        unsigned c = hl ? pal.onsel : r->flags & R_BAD ? pal.bad
                     : r->flags & R_DIM ? pal.mut : pal.ink;
        unsigned c2 = hl ? pal.sel2 : pal.mut;
        int rw = 0;

        if (hl)
            rbox(m, ry, w - 2*m, row_h - 1, RADIUS, bg, pal.bg);
        else if (i + 1 < l->n && i + 1 != l->sel && i + 1 < l->top + vis)
            box(PAD, ry + row_h - 1, w - 2*PAD, 1, pal.ring);
        if (r->icon >= 0)
        {
            icon_s(r->icon, x, ry + (row_h - ICON_S) / 2, c, bg);
            x += ICON_S + PAD;
        }
        if (r->flags & R_MORE)
        {
            int s = LCD_WIDTH >= 320 ? 4 : LCD_WIDTH >= 176 ? 3 : 2;
            chevron(end - s - 1, ry + row_h/2 - 1, s, c2, bg);
            end -= 2*s + (LCD_WIDTH >= 220 ? 6 : 3);
        }
        if (r->flags & R_SIGNAL)
        {
            signal_bars(end, ry + row_h/2 + row_h/5, r->value, c, bg,
                        hl ? pal.blue : pal.line);
            end -= LCD_WIDTH >= 320 ? 26 : 16;
        }
        else if (r->right[0])
        {
            /* the label first, but not all of the room */
            rw = MAX(end - x - text_width(r->text) - PAD/2, (end - x) * 4/10);
            rw = MIN(rw, text_width(r->right));
            textv(end - rw, ry, rw, row_h - 1, r->right, c2, bg, RIGHT);
            end -= rw + PAD/2;
        }
        textv(x, ry, end - x, row_h - 1, r->text, c, bg, LEFT);
    }

    if (l->n > vis)
    {
        int h = vis*row_h - 4, kh = h*vis / l->n;
        rbox(LCD_WIDTH - 5, y + 2, 3, h, 1, pal.ring, pal.bg);
        rbox(LCD_WIDTH - 5, y + 2 + (h - kh)*l->top / (l->n - vis), 3, kh, 1,
             pal.mut, pal.bg);
    }
}

static bool list_key(struct list *l, int k)
{
    if (k == K_PREV && l->sel > 0)
        l->sel--;
    else if (k == K_NEXT && l->sel < l->n - 1)
        l->sel++;
    else
        return false;
    return true;
}

/* ---------------------------------------------------------------------
 * Connecting
 * ------------------------------------------------------------------- */

/* The whole screen in one colour: icon, two lines and a hint */
static void state_screen(unsigned bg, unsigned fg, int icon, const char *l1,
                         const char *l2, const char *hint)
{
    int w = LCD_WIDTH - 2*PAD, room = LCD_HEIGHT - 2*font_h - PAD;
    int hh = hint ? paragraph(0, 0, w, hint, 0, 0, CENTRE,
                              MAX(1, MIN(3, room / font_h)), false) : 0;
    bool pic = room - hh >= ICON_L + PAD;
    int h = 2*font_h + (pic ? ICON_L + PAD : 0);
    int y = (LCD_HEIGHT - hh - h) / 2;

    box(0, 0, LCD_WIDTH, LCD_HEIGHT, bg);
    if (pic)
    {
        icon_l(icon, (LCD_WIDTH - ICON_L) / 2, y, fg, bg);
        y += ICON_L + PAD;
    }
    text(PAD, y, w, l1, fg, bg, CENTRE);
    text(PAD, y + font_h, w, l2, fg, bg, CENTRE);
    if (hint)
        paragraph(PAD, LCD_HEIGHT - hh - PAD/2, w, hint, fg, bg, CENTRE,
                  hh / font_h, true);
    rb->lcd_update();
}

static void pause_for(int ticks)
{
    long end = *rb->current_tick + ticks;

    while (TIME_BEFORE(*rb->current_tick, end) && plain_key(HZ/10) == K_NONE)
        poll_events();
}

/* Wait for the connection to come up or fail. The events are not relied
 * on alone: the status is also asked every second. Menu stops waiting,
 * the iPair keeps trying. */
static bool wait_connected(const struct device *to)
{
    static struct device d;
    static char l1[48];
    long end = *rb->current_tick + CONNECT_TIMEOUT;
    long next_ask = *rb->current_tick + HZ;
    unsigned char old_mac[6];
    /* while switching, the status may still show the old device */
    bool was_connected = pair.conn == CONN_CONNECTED
                         && !mac_equal(pair.mac, to->mac);
    int step = 0;

    d = *to;
    rb->memcpy(old_mac, pair.mac, 6);
    pair.conn = CONN_CONNECTING;
    while (TIME_BEFORE(*rb->current_tick, end))
    {
        int k;

        rb->snprintf(l1, sizeof(l1), "%s%s",
                     T(S_CONNECTING_TO),
                     &"..."[2 - step++ % 3]);
        state_screen(pal.wait, pal.onwait, kind_icon(d.kind), l1,
                     dev_name(&d), T(S_STOP_WAITING));

        k = wait_key(HZ/2);
        if (k == K_BACK || k == K_CLOSE)
            return false;
        if (TIME_AFTER(*rb->current_tick, next_ask))
        {
            next_ask = *rb->current_tick + HZ;
            load_status();
        }
        if (pair.conn == CONN_CONNECTED
            && (!was_connected || mac_equal(pair.mac, d.mac)
                || !mac_equal(pair.mac, old_mac)))
        {
            state_screen(pal.play, pal.onplay, IC_CHECK,
                         T(S_CONNECTED_TO),
                         pair.name[0] ? pair.name : dev_name(&d), NULL);
            pause_for(HZ*3/2);
            saved_changed = true;
            return true;
        }
        if (pair.conn == CONN_FAILED)
            break;
    }
    state_screen(pal.off, pal.ink, IC_CLOSE,
                 T(S_NOT_CONNECTED_TO), dev_name(&d),
                 T(S_PAIRING_RETRY));
    pause_for(HZ*4);
    return false;
}

static bool connect_device(const struct device *d)
{
    return check(command(CMD_CONNECT, d->mac, 6)) && wait_connected(d);
}

static void forget_device(const struct device *d)
{
    static char q[96];
    static struct device copy;

    copy = *d;
    rb->snprintf(q, sizeof(q), T(S_FORGET_Q), dev_name(&copy));
    if (confirm(q, T(S_FORGET)))
    {
        check(command(CMD_FORGET, copy.mac, 6));
        saved_changed = true;
    }
}

/* ---------------------------------------------------------------------
 * Find devices
 * ------------------------------------------------------------------- */

static bool start_scan(void)
{
    unsigned char secs = 0;     /* the iPair's default */

    nfound = 0;
    scan_done = false;
    return check(command(CMD_SCAN_START, &secs, 1));
}

/* Searching would make the music stutter, so the iPair only does it
 * without a connection */
static bool disconnect_first(void)
{
    static char q[128];
    long end;

    if (pair.conn != CONN_CONNECTED && pair.conn != CONN_CONNECTING)
        return true;
    rb->snprintf(q, sizeof(q), T(S_SWITCH_Q), your_device());
    if (!confirm(q, T(S_FIND)))
        return false;
    if (!check(command(CMD_DISCONNECT, NULL, 0)))
        return false;

    state_screen(pal.wait, pal.onwait, kind_icon(pair.kind),
                 T(S_DISCONNECTING), your_device(), NULL);
    end = *rb->current_tick + HZ*5;
    while (TIME_BEFORE(*rb->current_tick, end))
    {
        poll_events();
        if (pair.conn == CONN_IDLE)
            return true;
        rb->sleep(HZ/20);
    }
    if (load_status() && pair.conn == CONN_IDLE)
        return true;
    toast(T(S_NOT_DISCONNECTED),
          HZ*3);
    return false;
}

#define ID_RESCAN   (-2)

static void scan_draw(struct list *l)
{
    static char l2[48];
    int i;

    l->n = 0;
    for (i = 0; i < nfound; i++)
        add_row(l, kind_icon(found[i].kind), i, dev_name(&found[i]), NULL,
                R_SIGNAL)->value = found[i].rssi;
    if (scan_done)
        add_row(l, IC_SEARCH, ID_RESCAN, T(S_SEARCH_AGAIN), NULL, 0);

    title_bar(T(S_FIND_DEVICES));
    if (!scan_done)
    {
        rb->snprintf(l2, sizeof(l2), "%s%s", T(S_SEARCHING),
                     &"..."[2 - (*rb->current_tick / (HZ/2)) % 3]);
        band(title_h, pal.wait, pal.onwait, IC_BT, T(S_TURN_ON_PAIRING), l2,
             !nfound);
    }
    else if (nfound)
    {
        rb->snprintf(l2, sizeof(l2), T(S_N_FOUND), nfound);
        band(title_h, pal.off, pal.ink, IC_BT, T(S_CHOOSE), l2, true);
    }
    else
        band(title_h, pal.off, pal.ink, IC_BT, T(S_TURN_ON_PAIRING),
             T(S_NOTHING_FOUND), false);
    draw_list(l, title_h + band_h + 1);
    rb->lcd_update();
}

static void scan_screen(void)
{
    static struct list l;
    static struct device before;
    bool go_back = pair.conn == CONN_CONNECTED;

    rb->memcpy(before.mac, pair.mac, 6);
    if (!disconnect_first())
        return;
    if (start_scan())
    {
        rb->memset(&l, 0, sizeof(l));
        while (!CLOSING)
        {
            int k, id;

            scan_draw(&l);
            k = wait_key(HZ/4);
            if (k == K_BACK || k == K_LEFT)
                break;
            if (list_key(&l, k) || k != K_OK || !l.n)
                continue;
            id = l.rows[l.sel].id;
            if (id == ID_RESCAN)
            {
                if (!start_scan())
                    break;
                l.sel = 0;
            }
            else if (check(command(CMD_PAIR, found[id].mac, 6)))
            {
                scan_done = true;           /* PAIR ends the search */
                if (wait_connected(&found[id]))
                    return;
            }
        }
        if (!scan_done && !CLOSING)
            command(CMD_SCAN_STOP, NULL, 0);
    }
    /* nothing chosen: back to the device it was playing on */
    if (go_back && !CLOSING && pair.conn != CONN_CONNECTED)
        command(CMD_CONNECT, before.mac, 6);
}

/* ---------------------------------------------------------------------
 * Connect
 * ------------------------------------------------------------------- */

enum { ID_DISCONNECT = MAX_DEV, ID_FIND, ID_FORGET };

static void refresh(void)
{
    if (saved_changed)
        load_saved();
    /* the codec is known once streaming starts, a bit after connecting */
    if (conn_changed)
    {
        conn_changed = false;
        next_status = *rb->current_tick + HZ;
    }
    if (TIME_AFTER(*rb->current_tick, next_status))
    {
        load_status();
        conn_changed = false;
    }
    if (sound_changed && HAS_SOUND)
        load_sound(CMD_GET_SOUND);
}

static void connect_screen(void)
{
    static struct list l;
    static char s[64];

    rb->memset(&l, 0, sizeof(l));
    while (!CLOSING)
    {
        bool connected = pair.conn == CONN_CONNECTED;
        int i, k;

        refresh();
        l.n = 0;
        if (connected)
            add_row(&l, IC_CLOSE, ID_DISCONNECT, T(S_DISCONNECT),
                    NULL, 0);
        for (i = 0; i < nsaved; i++)
            if (!is_connected(saved[i].mac))
                add_row(&l, kind_icon(saved[i].kind), i, dev_name(&saved[i]),
                        T(S_CONNECT), 0);
        add_row(&l, IC_SEARCH, ID_FIND, connected || nsaved
                ? T(S_FIND_ANOTHER)
                : T(S_FIND_DEVICES), NULL, R_MORE);
        if (nsaved)
            add_row(&l, IC_TRASH, ID_FORGET, T(S_FORGET_SAVED), NULL, R_BAD);

        title_bar(T(S_CONNECT));
        state_band(title_h);
        draw_list(&l, title_h + band_h + 1);
        rb->lcd_update();

        k = wait_key(HZ/2);
        if (k == K_BACK || k == K_LEFT)
            return;
        if (list_key(&l, k) || (k != K_OK && k != K_RIGHT && k != K_HOLD))
            continue;

        i = l.rows[l.sel].id;
        if (i < MAX_DEV)
        {
            struct device *d = &saved[i];
            if (k == K_HOLD)
                forget_device(d);
            else
                connect_device(d);
        }
        else if (i == ID_DISCONNECT)
        {
            if (check(command(CMD_DISCONNECT, NULL, 0)))
            {
                rb->snprintf(s, sizeof(s), T(S_DISCONNECTED_FROM),
                             your_device());
                toast(s, HZ*3/2);
            }
        }
        else if (i == ID_FIND)
        {
            scan_screen();
            l.sel = 0;
        }
        else if (i == ID_FORGET)
        {
            for (i = 0; i < nsaved - 1 && !is_connected(saved[i].mac); i++) ;
            forget_device(&saved[i]);
            l.sel = 0;
        }
        load_status();
    }
}

/* ---------------------------------------------------------------------
 * Sound: the styles in one row, five bands, fuller sound. Left and right
 * choose what the wheel changes, select switches a band to its frequency.
 * ------------------------------------------------------------------- */

enum { F_STYLE = 0, F_BAND, F_FULLER = F_BAND + BANDS, F_COUNT };

static const int nice_freq[] = {
    20, 25, 30, 35, 40, 45, 50, 55, 60, 70, 80, 90, 100, 110, 125, 140, 160,
    180, 200, 225, 250, 280, 315, 355, 400, 450, 500, 560, 630, 700, 800, 900,
    1000, 1100, 1250, 1400, 1600, 1800, 2000, 2250, 2500, 2800, 3150, 3550,
    4000, 4500, 5000, 5600, 6300, 7000, 8000, 9000, 10000, 11000, 12500, 14000,
    16000, 18000, 20000,
};

static int step_freq(int f, int dir)
{
    int i, n = ARRAYLEN(nice_freq);

    if (dir > 0)
    {
        for (i = 0; i < n - 1 && nice_freq[i] <= f; i++) ;
        return nice_freq[i];
    }
    for (i = n - 1; i > 0 && nice_freq[i] >= f; i--) ;
    return nice_freq[i];
}

static void format_db(char *buf, size_t size, int half_db)
{
    int a = ABS(half_db);

    rb->snprintf(buf, size, "%s%d%s",
                 half_db > 0 ? "+" : half_db < 0 ? "-" : "", a / 2,
                 a & 1 ? ".5" : "");
}

static void format_freq(char *buf, size_t size, int f, bool unit)
{
    if (f < 1000)
        rb->snprintf(buf, size, unit ? "%d Hz" : "%d", f);
    else if (f % 1000 == 0)
        rb->snprintf(buf, size, unit ? "%d kHz" : "%dk", f / 1000);
    else if (f % 100 == 0)
        rb->snprintf(buf, size, unit ? "%d.%d kHz" : "%d.%dk", f / 1000,
                     f % 1000 / 100);
    else
        rb->snprintf(buf, size, unit ? "%d.%02d kHz" : "%d.%02dk", f / 1000,
                     f % 1000 / 10);
}

/* Where the parts of the sound screen are. The columns get what the text
 * leaves; with a large font some of the text has to go. */
static struct {
    bool title, names, hint;
    bool columns;               /* gain and frequency at each column, or */
                                /* else only of the chosen one, at hz_y */
    bool unit;                  /* room for "10 kHz", not only "10k" */
    int chip_y, chip_h, val_y, trk_y, trk_h, name_y, hz_y, full_y, full_h;
} sl;

#define COL_W   ((LCD_WIDTH - 2*PAD) / BANDS)

static void measure_sound(void)
{
    const int trk_min = LCD_HEIGHT / 5, trk_max = LCD_HEIGHT * 2 / 5;
    int step, i, y, gap;

    sl.columns = text_width("-12.5") <= COL_W && text_width("12.5k") <= COL_W;
    sl.unit = text_width("12.5 kHz") < COL_W;
    sl.chip_h = font_h + SPACE - 1;
    sl.full_h = font_h + SPACE/2;
    for (step = 0; ; step++)
    {
        int used;

        sl.names = sl.columns && step < 1;
        for (i = 0; i < BANDS; i++)
            if (text_width(T(S_DEEP + i)) > COL_W)
                sl.names = false;
        sl.hint = step < 2;
        sl.title = step < 3;
        used = (sl.title ? title_h : 1) + sl.chip_h + sl.full_h
               + ((sl.columns ? 2 : 1) + sl.names + sl.hint) * font_h + 4*GAP;
        sl.trk_h = LCD_HEIGHT - used;
        if (sl.trk_h >= trk_min || step == 3)
            break;
    }
    gap = GAP;
    if (sl.trk_h > trk_max)
    {
        gap += (sl.trk_h - trk_max) / 4;
        sl.trk_h = trk_max;
    }
    sl.trk_h = MAX(sl.trk_h, 8);

    y = sl.title ? title_h : 1;
    sl.chip_y = y;
    y += sl.chip_h + gap;
    sl.val_y = y;
    y += sl.columns ? font_h + 1 : 0;
    sl.trk_y = y;
    y += sl.trk_h + GAP/2 + 1;
    sl.name_y = y;
    y += sl.names ? font_h : 0;
    sl.hz_y = y;
    sl.full_y = y + font_h + gap;
}

static void draw_styles(bool focus)
{
    int cur = current_style(), first = cur < 0 ? -1 : 0;
    int gap = LCD_WIDTH >= 220 ? 6 : 3, pad = LCD_WIDTH >= 220 ? 9 : 5;
    int i, x, total = 0, at = 0, w[NSTYLES + 1], shift;

    for (i = first; i < NSTYLES; i++)
    {
        w[i - first] = text_width(style_name(i)) + 2*pad;
        if (i == cur)
            at = total + w[i - first] / 2;
        total += w[i - first] + gap;
    }
    /* keep the chosen one in the middle when they do not all fit */
    shift = MAX(0, MIN(at - LCD_WIDTH/2, total - gap - (LCD_WIDTH - 2*PAD)));
    x = PAD - shift;
    for (i = first; i < NSTYLES; i++)
    {
        int cw = w[i - first];
        bool on = i == cur;
        unsigned bg = !on ? pal.soft : focus ? pal.sel : pal.tint;
        unsigned c = !on ? pal.ink : focus ? pal.onsel : pal.blue;

        if (x + cw > 0 && x < LCD_WIDTH)
        {
            if (on && !focus)
                quiet_box(x, sl.chip_y, cw, sl.chip_h, RADIUS, bg, pal.bg);
            else
                rbox(x, sl.chip_y, cw, sl.chip_h, RADIUS, bg, pal.bg);
            put(x + pad, sl.chip_y + (sl.chip_h - font_h + 1)/2, style_name(i),
                c, bg);
        }
        x += cw + gap;
    }
}

static void draw_bands(int focus, bool edit_freq)
{
    int i;
    char s[16], line[64];

    for (i = 0; i < BANDS; i++)
    {
        int x = PAD + i*COL_W, tx = x + (COL_W - TRK_W) / 2;
        int mid = sl.trk_y + sl.trk_h/2, g = snd.gain[i];
        int len = MIN(ABS(g), GAIN_MAX) * (sl.trk_h/2 - 3) / GAIN_MAX;
        bool on = focus == F_BAND + i;
#ifdef HAVE_LCD_COLOR
        unsigned bar = pal.blue, knob = pal.ink, zero = pal.mut;

        rbox(tx, sl.trk_y, TRK_W, sl.trk_h, RADIUS, on ? pal.tint : pal.ring,
             pal.bg);
#else
        /* the selected one is white on black */
        unsigned bar = on ? pal.bg : pal.ink, knob = bar, zero = bar;

        if (on)
            rbox(tx, sl.trk_y, TRK_W, sl.trk_h, RADIUS, pal.ink, pal.bg);
        else
            quiet_box(tx, sl.trk_y, TRK_W, sl.trk_h, RADIUS, pal.bg, pal.bg);
#endif
        if (!snd.on)
            len = 0;
        if (len)
            box(tx + 2*(LCD_DEPTH < 16), g > 0 ? mid - len : mid,
                TRK_W - 4*(LCD_DEPTH < 16), len, bar);
        else
            box(tx + 2, mid, TRK_W - 4, 1, zero);
        {
            int hh = LCD_WIDTH >= 320 ? 4 : LCD_WIDTH >= 220 ? 3 : 2;
            int y = (g > 0 ? mid - len : mid + len) - hh/2;
            rbox(tx + 3, y, TRK_W - 6, hh, hh/2, knob, bar);
        }

        format_db(s, sizeof(s), g);
        if (sl.columns)
            text(x, sl.val_y, COL_W, s, on ? pal.blue : pal.ink, pal.bg,
                 CENTRE);
        else if (on)
        {
            rb->snprintf(line, sizeof(line), "%s %s dB", T(S_DEEP + i), s);
            format_freq(s, sizeof(s), snd.freq[i], true);
            text(PAD, sl.hz_y, LCD_WIDTH - 3*PAD - text_width(s), line,
                 pal.blue, pal.bg, LEFT);
        }
        if (sl.names)
            text(x, sl.name_y, COL_W, T(S_DEEP + i), on ? pal.blue : pal.ink,
                 pal.bg, CENTRE);
        if (sl.columns)
            format_freq(s, sizeof(s), snd.freq[i], sl.unit);
        if (sl.columns || on)
        {
            int w = text_width(s), at = x + (COL_W - w)/2;

            if (!sl.columns)
                at = LCD_WIDTH - PAD - w;
            if (on && edit_freq)
                rbox(at - 3, sl.hz_y - 1, w + 6, font_h + 2, 3, pal.sel,
                     pal.bg);
            put(at, sl.hz_y, s, !on ? pal.mut : edit_freq ? pal.onsel
                : pal.blue, on && edit_freq ? pal.sel : pal.bg);
        }
    }
}

/* A bar with a knob, v of max */
static void slider(int x, int y, int w, int h, int v, int max, unsigned c,
                   unsigned bg)
{
    int t = MAX(3, h / 3), k = x + (w - h) * v / max;

#ifdef HAVE_LCD_COLOR
    rbox(x, y + (h - t)/2, w, t, t/2, pal.ring, bg);
#else
    box(x, y + h/2, w, 1, pal.ink);
#endif
    if (v)
        rbox(x, y + (h - t)/2, k - x + h/2, t, t/2, c, bg);
    rbox(k, y, h, h, h/2, c, bg);
    if (h > 8)
        rbox(k + 3, y + 3, h - 6, h - 6, (h - 6)/2, bg, c);
}

static void draw_fuller(bool focus)
{
    const char *name = T(S_FULLER_LONG);
    char s[16];
    int h = LCD_WIDTH >= 220 ? 13 : 7, m = LCD_WIDTH >= 220 ? 4 : 1;
    int vw = MAX(text_width("+12.5"), text_width(T(S_OFF)));
    int w = LCD_WIDTH - 2*PAD - vw - PAD, lw;   /* the name and the bar */
    unsigned bg = focus ? pal.tint : pal.bg, c = focus ? pal.blue : pal.mut;

#ifndef HAVE_LCD_COLOR
    bg = pal.bg;
    c = pal.ink;
    if (focus)
    {
        rbox(m, sl.full_y, LCD_WIDTH - 2*m, sl.full_h, RADIUS, pal.ink, bg);
        rbox(m + 1, sl.full_y + 1, LCD_WIDTH - 2*m - 2, sl.full_h - 2,
             RADIUS - 1, bg, pal.ink);
    }
#else
    if (focus)
        rbox(m, sl.full_y, LCD_WIDTH - 2*m, sl.full_h, RADIUS, bg, pal.bg);
#endif
    if (snd.fuller)
        format_db(s, sizeof(s), snd.fuller_db);
    else
        rb->strlcpy(s, T(S_OFF), sizeof(s));
    if (text_width(name) > w * 7/10)
        name = T(S_FULLER);
    lw = MIN(text_width(name), w * 7/10) + PAD;
    lw = MAX(lw, w - LCD_WIDTH * 4/10);
    textv(PAD, sl.full_y, lw - PAD/2, sl.full_h, name,
          focus ? pal.blue : pal.ink, bg, LEFT);
    slider(PAD + lw, sl.full_y + (sl.full_h - h)/2, w - lw, h,
           snd.fuller ? snd.fuller_db : 0, FULLER_MAX, c, bg);
    textv(LCD_WIDTH - PAD - vw, sl.full_y, vw, sl.full_h, s,
          focus ? pal.blue : pal.ink, bg, RIGHT);
}

/* What the keys do, at the bottom: as many of the parts as fit */
static void draw_hint(const char *a, const char *b, const char *c)
{
    const char * const part[] = { a, b, c };
    static char s[128];
    int i;

    s[0] = '\0';
    for (i = 0; i < (int)ARRAYLEN(part) && part[i]; i++)
    {
        int n = rb->strlen(s);

        rb->snprintf(s + n, sizeof(s) - n, "%s%s", i ? "   " : "", part[i]);
        if (i && text_width(s) > LCD_WIDTH - 4)
        {
            s[n] = '\0';
            break;
        }
    }
    text(2, LCD_HEIGHT - font_h, LCD_WIDTH - 4, s, pal.mut, pal.bg, CENTRE);
}

static void sound_draw(int focus, bool edit_freq)
{
    if (sl.title)
        title_bar(T(S_SOUND));
    else
        box(0, 0, LCD_WIDTH, LCD_HEIGHT, pal.bg);
    draw_styles(focus == F_STYLE);
    draw_bands(focus, edit_freq);
    draw_fuller(focus == F_FULLER);
    if (sl.hint)
    {
        char bands[32];

        rb->snprintf(bands, sizeof(bands), "%s: %s", focus == F_STYLE ? ">"
                     : focus == F_FULLER ? "<" : "< >", T(S_BANDS));
        if (focus == F_STYLE)
            draw_hint(T(S_WHEEL_STYLE), bands, NULL);
        else if (focus == F_FULLER)
            draw_hint(T(S_WHEEL_ADJUST), bands, NULL);
        else if (edit_freq)
            draw_hint(T(S_WHEEL_HZ), T(S_SELECT_DONE), NULL);
        else
            draw_hint(T(S_SELECT_HZ), bands, T(S_WHEEL_ADJUST));
    }
    rb->lcd_update();
}

static void change_sound(int focus, bool edit_freq, int dir)
{
    if (focus == F_STYLE)
    {
        int s = current_style();
        /* from a custom sound the wheel starts at the first style */
        apply_style(s < 0 ? 0 : MAX(0, MIN(s + dir, NSTYLES - 1)));
    }
    else if (focus == F_FULLER)
    {
        int v = (snd.fuller ? snd.fuller_db : 0) + dir;
        v = MAX(0, MIN(v, FULLER_MAX));
        snd.fuller = v > 0;
        if (v)
        {
            snd.fuller_db = v;
            snd.on = true;
        }
    }
    else
    {
        int i = focus - F_BAND;
        snd.on = true;
        if (edit_freq)
            snd.freq[i] = step_freq(snd.freq[i], dir);
        else
            snd.gain[i] = MAX(-GAIN_MAX, MIN(snd.gain[i] + dir, GAIN_MAX));
    }
}

static void sound_screen(void)
{
    int focus = F_STYLE;
    bool edit_freq = false, unsent = false, redraw = true;
    long send_at = *rb->current_tick;

    measure_sound();
    load_sound(CMD_GET_SOUND);
    while (!CLOSING)
    {
        int k;

        if (redraw)
            sound_draw(focus, edit_freq);
        k = wait_key(POLL_TICKS);
        redraw = k != K_NONE;
        switch (k)
        {
        case K_PREV: case K_NEXT:
            change_sound(focus, edit_freq, k == K_NEXT ? 1 : -1);
            unsent = true;
            break;
        case K_LEFT:
            focus = MAX(0, focus - 1);
            edit_freq = false;
            break;
        case K_RIGHT:
            focus = MIN(F_COUNT - 1, focus + 1);
            edit_freq = false;
            break;
        case K_OK:
            if (focus >= F_BAND && focus < F_BAND + BANDS)
                edit_freq = !edit_freq;
            break;
        case K_HOLD:
            if (confirm(T(S_RESET_Q),
                        T(S_RESET)))
            {
                check(load_sound(CMD_RESET_SOUND) ? ST_OK : ST_FAILED);
                unsent = edit_freq = false;
            }
            break;
        }
        /* not more often than the line can take while the wheel turns */
        if (unsent && (k == K_BACK
                       || TIME_AFTER(*rb->current_tick, send_at)))
        {
            unsent = false;
            send_at = *rb->current_tick + HZ/8;
            if (!check(send_sound()))
                return;
        }
        else if (sound_changed && !unsent)
        {
            load_sound(CMD_GET_SOUND);      /* changed from the phone app */
            redraw = true;
        }
        if (k == K_BACK)
            return;
    }
}

/* ---------------------------------------------------------------------
 * Settings
 * ------------------------------------------------------------------- */

static void format_auto_off(int secs, char *buf, size_t size)
{
    if (secs == 0)
        rb->strlcpy(buf, T(S_NEVER), size);
    else
        rb->snprintf(buf, size, T(S_N_MIN), (secs + 30) / 60);
}

static void auto_off_screen(void)
{
    int min = MIN((pair.auto_off + 30) / 60, AUTO_OFF_MAX);
    static char s[160];

    while (!CLOSING)
    {
        int w = LCD_WIDTH - 2*PAD, room = LCD_HEIGHT - title_h, y, k, th;
        int kh = LCD_WIDTH >= 320 ? 22 : LCD_WIDTH >= 176 ? 15 : 11;
        bool hint = room >= 5*font_h + kh + 2*PAD;

        if (min)
            rb->snprintf(s, sizeof(s), T(S_OFF_AFTER), min);
        else
            rb->strlcpy(s, T(S_ALWAYS_ON), sizeof(s));
        if (hint)
            room -= font_h;
        th = room - font_h - kh - 2*PAD;        /* for the explanation */
        th = th < font_h ? 0 : paragraph(0, 0, w, s, 0, 0, CENTRE,
                                         MIN(3, th / font_h), false);

        title_bar(T(S_AUTO_OFF));
        y = title_h + (room - font_h - kh - 2*PAD - th) / 3;
        if (th)
            paragraph(PAD, y + font_h + kh + 2*PAD, w, s, pal.mut, pal.bg,
                      CENTRE, th / font_h, true);
        format_auto_off(min*60, s, sizeof(s));
        text(PAD, y, w, s, pal.ink, pal.bg, CENTRE);
        slider(2*PAD, y + font_h + PAD, LCD_WIDTH - 4*PAD, kh, min,
               AUTO_OFF_MAX, pal.blue, pal.bg);
        if (hint)
            draw_hint(T(S_SELECT_SAVE), T(S_WHEEL_ADJUST), T(S_MENU_CANCEL));
        rb->lcd_update();

        k = wait_key(HZ);
        if (k == K_BACK || k == K_LEFT)
            return;
        if (k == K_PREV)
            min = MAX(0, min - 1);
        else if (k == K_NEXT)
            min = MIN(AUTO_OFF_MAX, min + 1);
        else if (k == K_OK)
        {
            unsigned char val[2] = { (min*60) >> 8, (min*60) & 0xFF };
            unsigned char out[MSG_MAX];
            int n = 0;

            if (check(request(CMD_SET_AUTOOFF, val, 2, out, sizeof(out), &n)))
            {
                pair.auto_off = n >= 2 ? (out[0] << 8) | out[1] : min*60;
                toast(T(S_SAVED), HZ);
            }
            return;
        }
    }
}

static void info_screen(void)
{
    static struct list l;
    char s[NAME_LEN];

    rb->memset(&l, 0, sizeof(l));
    add_row(&l, IC_NONE, 0, T(S_MODEL), model_name(), 0);
    add_row(&l, IC_NONE, 0, T(S_SOFTWARE), pair.fw, 0);
    if (pair.conn == CONN_CONNECTED && pair.codec != 0xFF)
        rb->snprintf(s, sizeof(s), "%s, bitpool %d",
                     pair.codec == 1 ? "SBC XQ" : "SBC", pair.bitpool);
    else
        rb->strlcpy(s, T(S_NOT_PLAYING), sizeof(s));
    add_row(&l, IC_NONE, 0, "Bluetooth", s, 0);
    add_row(&l, IC_NONE, 0, T(S_PLUGIN), APP_VERSION, 0);

    while (!CLOSING)
    {
        int k;

        title_bar(T(S_ABOUT));
        draw_list(&l, title_h + 1);
        rb->lcd_update();
        k = wait_key(HZ);
        if (k == K_BACK || k == K_LEFT || k == K_OK)
            return;
        list_key(&l, k);
    }
}

#ifdef HAVE_LCD_COLOR
#define CFG_FILE PLUGIN_APPS_DATA_DIR "/ipair.cfg"

static void load_look(void)
{
    char c = '0';
    int fd = rb->open(CFG_FILE, O_RDONLY);

    if (fd >= 0)
    {
        rb->read(fd, &c, 1);
        rb->close(fd);
    }
    dark = c == '1';
}

static void save_look(void)
{
    int fd = rb->open(CFG_FILE, O_WRONLY|O_CREAT|O_TRUNC, 0666);

    if (fd >= 0)
    {
        rb->write(fd, dark ? "1\n" : "0\n", 2);
        rb->close(fd);
    }
}
#endif

enum { SET_AUTOOFF = 0, SET_LOOK, SET_INFO };

static void settings_screen(void)
{
    static struct list l;
#ifdef HAVE_LCD_COLOR
    bool was_dark = dark;
#endif

    rb->memset(&l, 0, sizeof(l));
    while (!CLOSING)
    {
        char t[24];
        int k;

        l.n = 0;
        format_auto_off(pair.auto_off, t, sizeof(t));
        add_row(&l, IC_TIMER, SET_AUTOOFF, T(S_AUTO_OFF), t, R_MORE);
#ifdef HAVE_LCD_COLOR
        add_row(&l, IC_THEME, SET_LOOK, T(S_LOOK),
                dark ? T(S_DARK) : T(S_LIGHT), 0);
#endif
        add_row(&l, IC_INFO, SET_INFO, T(S_ABOUT), NULL, R_MORE);
        title_bar(T(S_SETTINGS));
        draw_list(&l, title_h + 1);
        rb->lcd_update();

        k = wait_key(HZ);
        if (k == K_BACK || k == K_LEFT)
            break;
        if (list_key(&l, k) || (k != K_OK && k != K_RIGHT))
            continue;
        switch (l.rows[l.sel].id)
        {
        case SET_AUTOOFF:
            auto_off_screen();
            break;
#ifdef HAVE_LCD_COLOR
        case SET_LOOK:
            dark = !dark;
            set_palette();
            break;
#endif
        case SET_INFO:
            info_screen();
            break;
        }
    }
#ifdef HAVE_LCD_COLOR
    if (dark != was_dark)
        save_look();
#endif
}

/* ---------------------------------------------------------------------
 * The first screen
 * ------------------------------------------------------------------- */

enum {
    PLUG_NONE,      /* no iPair yet */
    PLUG_LOADING,   /* it is there, its state is being loaded */
    PLUG_FOUND      /* it answered: show which one it is */
};

static void plug_draw(int state)
{
    const struct art_pic *p = &pic_any;
    const char *s = T(S_PLUG_IN), *s2 = NULL;
    int w = LCD_WIDTH - 2*PAD, th = 2*font_h;
    int ty = MIN(LCD_HEIGHT * 64/100, LCD_HEIGHT - th - PAD);
    unsigned top = pal.play, bottom = pal.play, fg = pal.onplay;

    if (state == PLUG_LOADING)
    {
        s = T(S_CONNECTING_IPAIR);
        s2 = T(S_ONE_MOMENT);
    }
    else if (state == PLUG_FOUND)
    {
        s = model_name();
        s2 = T(S_PLUGGED_IN);
        if (pair.model)     /* old software does not tell the model */
            p = pair.model == MODEL_PRO ? &pic_big_pro : &pic_big;
#ifdef HAVE_LCD_COLOR
        if (pair.model && ty < p->h)
            p = pair.model == MODEL_PRO ? &pic_pro : &pic_std;
#endif
    }
#ifdef HAVE_LCD_COLOR
    bottom = HEX(0x1947C6);
#else
    top = bottom = pal.bg;
    fg = pal.ink;
#endif
    box(0, 0, LCD_WIDTH, ty, top);
    box(0, ty, LCD_WIDTH, LCD_HEIGHT - ty, bottom);
    if (ty >= p->h)
        picture(p, (LCD_WIDTH - p->w) / 2, (ty - p->h + 1) / 2, top);
    if (!s2)
        th = font_h;
    ty += (LCD_HEIGHT - ty - th) / 2;
    text(PAD, ty, w, s, fg, bottom, CENTRE);
    if (s2)
        text(PAD, ty + font_h, w, s2, fg, bottom, CENTRE);
    rb->lcd_update();
}

/* Which iPair it is, for a moment or until a key */
static void show_found(void)
{
    long end = *rb->current_tick + HZ*3/2;

    plug_draw(PLUG_FOUND);
    while (TIME_BEFORE(*rb->current_tick, end))
        if (wait_key(HZ/10) != K_NONE)
            break;
}

#ifdef HAVE_LCD_COLOR
static void home_head(const char *clock)
{
    const struct art_pic *p = pair.model == MODEL_PRO ? &pic_pro : &pic_std;
    int y = strip_h + (head_h - strip_h - 2*font_h) / 2 - 1;
    int d = LCD_WIDTH >= 320 ? 7 : 5, w = LCD_WIDTH - 3*PAD - p->w;

    textv(PAD, 0, LCD_WIDTH/2, strip_h, clock, pal.ink, pal.head, LEFT);
    text(PAD, y, w, model_name(), pal.ink, pal.head, LEFT);
    y += font_h;
    rbox(PAD, y + (font_h - d) / 2 + 1, d, d, d/2, pal.blue, pal.head);
    text(PAD + d + 5, y, w - d - 5, T(S_PLUGGED_IN), pal.ink, pal.head, LEFT);
    picture(p, LCD_WIDTH - PAD - p->w, head_h - p->h, pal.head);
}
#endif

static void home_draw(struct list *l)
{
    int bat = strip_h - (LCD_DEPTH < 16);
    char s[16];

    box(0, 0, LCD_WIDTH, LCD_HEIGHT, pal.bg);
    box(0, 0, LCD_WIDTH, head_h, pal.head);
    clock_text(s, sizeof(s));
    battery(LCD_WIDTH - PAD, 0, bat, pal.ink, pal.head);
#ifdef HAVE_LCD_COLOR
    if (show_picture)
        home_head(s);
    else
#endif
    {
        int cw = text_width(s), right = LCD_WIDTH - 2*PAD - 2*BATTERY_H - 2;

        textv(right - cw, 0, cw, bat, s, pal.ink, pal.head, RIGHT);
        textv(PAD, 0, right - cw - 2*PAD, bat, model_name(), pal.ink, pal.head,
              LEFT);
    }
    state_band(head_h);
#ifndef HAVE_LCD_COLOR
    box(0, head_h, LCD_WIDTH, 1, pal.ink);
#endif

    l->n = 0;
    add_row(l, IC_SOUND, 0, T(S_SOUND), HAS_SOUND ? style_name(current_style())
            : T(S_NEEDS_UPDATE), HAS_SOUND ? R_MORE : R_DIM);
    add_row(l, IC_BT, 1, T(S_CONNECT), NULL, R_MORE);
    add_row(l, IC_SETTINGS, 2, T(S_SETTINGS), NULL, R_MORE);
    draw_list(l, head_h + band_h
              + MAX(0, LCD_HEIGHT - head_h - band_h - 3*row_h) / 2);
    rb->lcd_update();
}

static void go_offline(void)
{
    online = gone = false;
    rb->memset(&pair, 0, sizeof(pair));
    pair.codec = 0xFF;
    nsaved = nfound = 0;
    conn_changed = saved_changed = found_changed = sound_changed = false;
}

/* Load the state of the iPair */
static void go_online(void)
{
    arrived = false;
    plug_draw(PLUG_LOADING);
    rb->iap_plab_flush();
    if (!load_hello())
    {
        next_try = *rb->current_tick + HZ*3;
        return;
    }
    online = true;
    load_status();
    load_saved();
    if (HAS_SOUND && !load_sound(CMD_GET_SOUND))
        pair.caps &= ~CAP_SOUND;
    show_found();
}

static void main_screen(void)
{
    static struct list l;

    rb->memset(&l, 0, sizeof(l));
    go_offline();
    next_try = *rb->current_tick - 1;

    while (!usb_connected)
    {
        int k;

        if (gone || (online && !rb->iap_plab_present()))
        {
            go_offline();
            l.sel = 0;
        }
        if (!online && rb->iap_plab_present()
            && (arrived || TIME_AFTER(*rb->current_tick, next_try)))
            go_online();
        arrived = false;

        if (online)
        {
            refresh();
            home_draw(&l);
        }
        else
            plug_draw(PLUG_NONE);

        k = wait_key(HZ/2);
        if (k == K_BACK || k == K_LEFT)
            return;
        if (k == K_CLOSE || !online || list_key(&l, k)
            || (k != K_OK && k != K_RIGHT))
            continue;
        switch (l.sel)
        {
        case 0:
            if (HAS_SOUND)
                sound_screen();
            else
                toast(T(S_UPDATE_HOW), HZ*5);
            break;
        case 1:
            connect_screen();
            break;
        case 2:
            settings_screen();
            break;
        }
    }
}

enum plugin_status plugin_start(const void *parameter)
{
    unsigned i;

    (void)parameter;
    for (i = 0; i < ARRAYLEN(languages); i++)
        if (!rb->strcmp((const char *)rb->global_settings->lang_file,
                        languages[i].file))
            texts = languages[i].texts;
#ifdef HAVE_LCD_COLOR
    load_look();
#endif
    set_palette();

    rb->iap_plab_ui_open(true);     /* no popups from the core meanwhile */
    rb->viewportmanager_theme_enable(SCREEN_MAIN, false, NULL);
#if LCD_DEPTH > 1
    rb->lcd_set_backdrop(NULL);
#endif
    rb->lcd_set_drawmode(DRMODE_SOLID);
    rb->lcd_setfont(FONT_UI);
    measure();
    no_hooks = !in_font(0x1EA3);

    main_screen();

#if LCD_DEPTH > 1
    colours(LCD_DEFAULT_FG, LCD_DEFAULT_BG);
#endif
    rb->lcd_setfont(FONT_UI);
    rb->viewportmanager_theme_undo(SCREEN_MAIN, false);
    rb->iap_plab_ui_open(false);

    return usb_connected ? PLUGIN_USB_CONNECTED : PLUGIN_OK;
}
