/***************************************************************************
 *             __________               __   ___.
 *   Open      \______   \ ____   ____ |  | _\_ |__   _______  ___
 *   Source     |       _//  _ \_/ ___\|  |/ /| __ \ /  _ \  \/  /
 *   Jukebox    |    |   (  <_> )  \___|    < | \_\ (  <_> > <  <
 *   Firmware   |____|_  /\____/ \___  >__|_ \|___  /\____/__/\_ \
 *                     \/            \/     \/    \/            \/
 *
 * A fake iPair for the simulator, to work on the ipair plugin without
 * hardware. Built only with PLAB_FAKE_DONGLE defined
 * (add it to autoconf.h of a simulator build). From the environment:
 * PLAB_FAKE_ABSENT=1 not plugged in, PLAB_FAKE_PRO=1 an iPair Pro,
 * PLAB_FAKE_OLD=1 a firmware before protocol v3 (no sound commands),
 * PLAB_FAKE_NEW=1 no device paired yet.
 *
 * All files in this archive are subject to the GNU General Public License.
 * See the file COPYING in the source tree root for full license agreement.
 *
 * This software is distributed on an "AS IS" basis, WITHOUT WARRANTY OF ANY
 * KIND, either express or implied.
 *
 ****************************************************************************/
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "system.h"
#include "kernel.h"
#include "iap-plab.h"

#define SLOTS 32

struct msg {
    long due;                   /* tick when it becomes readable */
    unsigned char len;
    unsigned char data[IAP_PLAB_MAXLEN];
};

static struct msg q[SLOTS];
static int nq;

struct fdev {
    unsigned char mac[6];
    const char *name;
    bool fails;
    unsigned char kind;     /* 1 headphones, 2 speaker */
    unsigned char cod[3];
};

static const struct fdev scan_list[] = {
    { {0x11,0x22,0x33,0x44,0x55,0x01}, "Sony WF-1000XM5", false, 1, {0x24,0x04,0x18} },
    { {0x11,0x22,0x33,0x44,0x55,0x02}, "Marshall Stanmore II", false, 2, {0x24,0x04,0x14} },
    { {0x11,0x22,0x33,0x44,0x55,0x03}, "Xiaomi Sound Pocket", true, 2, {0x24,0x04,0x14} },
};

/* the iPair keeps one device */
#define MAX_SAVED 1
static struct fdev saved[MAX_SAVED + 1] = {
    { {0xAA,0xBB,0xCC,0x00,0x00,0x01}, "WH-1000XM4", false, 1, {0} },
};
static int nsaved = 1;
static int conn = 2;            /* connected to saved[0] */
static unsigned char conn_mac[6] = {0xAA,0xBB,0xCC,0x00,0x00,0x01};
static const char *conn_name = "WH-1000XM4";
static unsigned char conn_kind = 1;
static int hq = 0, hq_pending = 0, auto_off = 600;

/* v3 sound block: on, bands, bands * (freq hi, freq lo, gain), fuller,
 * fuller_db; gains in 0.5 dB steps */
static const unsigned char sound_default[] = {
    1, 5, 0,80,0, 0,250,0, 3,232,0, 15,160,0, 39,16,0, 0, 16
};
static unsigned char sound[sizeof(sound_default)] = {
    1, 5, 0,80,12, 0,250,7, 3,232,0, 15,160,0, 39,16,1, 0, 16
};

static bool env(const char *name)
{
    const char *e = getenv(name);
    return e && *e == '1';
}

static unsigned char *put_str(unsigned char *p, const char *s)
{
    size_t n = strlen(s);
    if (n > 32)
        n = 32;
    memcpy(p, s, n);
    p[n] = 0;
    return p + n + 1;
}

static void push(long delay, const unsigned char *d, int len)
{
    if (nq >= SLOTS || len > IAP_PLAB_MAXLEN)
        return;
    q[nq].due = current_tick + delay;
    q[nq].len = len;
    memcpy(q[nq].data, d, len);
    nq++;
}

static void reply(unsigned char cmd, unsigned char seq, unsigned char st,
                  const unsigned char *d, int len)
{
    unsigned char m[IAP_PLAB_MAXLEN];
    m[0] = cmd | 0x80;
    m[1] = seq;
    m[2] = st;
    memcpy(m + 3, d, len);
    push(HZ/20, m, len + 3);
}

static void ev_conn(long delay, int state, int kind,
                    const unsigned char *mac, const char *name)
{
    unsigned char m[IAP_PLAB_MAXLEN], *p = m;
    *p++ = 0xC0; *p++ = 0; *p++ = state; *p++ = kind;
    memcpy(p, mac, 6); p += 6;
    p = put_str(p, name);
    push(delay, m, p - m);
}

static int find_saved(const unsigned char *mac)
{
    int i;
    for (i = 0; i < nsaved; i++)
        if (!memcmp(saved[i].mac, mac, 6))
            return i;
    return -1;
}

static const struct fdev *find_any(const unsigned char *mac)
{
    unsigned i;
    int s = find_saved(mac);
    if (s >= 0)
        return &saved[s];
    for (i = 0; i < ARRAYLEN(scan_list); i++)
        if (!memcmp(scan_list[i].mac, mac, 6))
            return &scan_list[i];
    return NULL;
}

static void do_connect(const struct fdev *d, bool pair)
{
    ev_conn(HZ/10, 1, d->kind, d->mac, d->name);
    if (d->fails)
    {
        ev_conn(HZ*3, 3, d->kind, d->mac, d->name);
        return;
    }
    conn = 2;
    memcpy(conn_mac, d->mac, 6);
    conn_name = d->name;
    conn_kind = d->kind;
    ev_conn(pair ? HZ*3 : HZ*2, 2, d->kind, d->mac, d->name);
    if (pair && find_saved(d->mac) < 0)
    {
        static const unsigned char changed[] = { 0xC3, 0 };
        if (nsaved >= MAX_SAVED)
            nsaved = 0;
        saved[nsaved++] = *d;
        push(HZ*3 + 1, changed, 2);
    }
}

static void handle(const unsigned char *m, int len)
{
    unsigned char cmd = m[0], seq = m[1], out[IAP_PLAB_MAXLEN] = {0}, *p = out;
    const unsigned char *d = m + 2;
    int i;
    (void)len;

    switch (cmd)
    {
    case 0x01:
        *p++ = env("PLAB_FAKE_OLD") ? 2 : 3;
        p = put_str(p, env("PLAB_FAKE_OLD") ? "JL-2.2" : "V2.15.0");
        *p++ = env("PLAB_FAKE_OLD") ? 0 : 2;
        if (!env("PLAB_FAKE_OLD"))
            *p++ = env("PLAB_FAKE_PRO") ? 2 : 1;
        break;
    case 0x02:
        *p++ = conn;
        *p++ = conn == 2 ? hq : 0xFF;
        *p++ = conn == 2 ? (hq ? 47 : 53) : 0;
        *p++ = hq;
        *p++ = hq_pending;
        *p++ = auto_off >> 8;
        *p++ = auto_off & 0xFF;
        *p++ = nsaved;
        *p++ = conn_kind;
        memcpy(p, conn_mac, 6); p += 6;
        p = put_str(p, conn == 2 ? conn_name : "");
        break;
    case 0x03:
        *p++ = nsaved;
        *p++ = d[0];
        if (d[0] >= nsaved)
        {
            reply(cmd, seq, nsaved ? 2 : 0, out, p - out);
            return;
        }
        *p++ = (conn == 2 && !memcmp(conn_mac, saved[d[0]].mac, 6)) ? 1 : 0;
        *p++ = saved[d[0]].kind;
        memcpy(p, saved[d[0]].mac, 6); p += 6;
        p = put_str(p, saved[d[0]].name);
        break;
    case 0x04:
        if (conn == 1 || conn == 2)
        {
            reply(cmd, seq, 1, out, 0);     /* BUSY: connected */
            return;
        }
        for (i = 0; i < (int)ARRAYLEN(scan_list); i++)
        {
            unsigned char e[IAP_PLAB_MAXLEN], *q2 = e;
            *q2++ = 0xC1; *q2++ = 0;
            memcpy(q2, scan_list[i].mac, 6); q2 += 6;
            *q2++ = (unsigned char)(-50 - 10*i);
            memcpy(q2, scan_list[i].cod, 3); q2 += 3;
            q2 = put_str(q2, scan_list[i].name);
            push(HZ*(1+i), e, q2 - e);
        }
        {
            static const unsigned char done[] = { 0xC2, 0, 3 };
            push(HZ*5, done, 3);
        }
        break;
    case 0x05:
        break;
    case 0x06:
    case 0x07:
    {
        const struct fdev *f = find_any(d);
        if (!f)
        {
            reply(cmd, seq, 3, out, 0);
            return;
        }
        do_connect(f, cmd == 0x06);
        break;
    }
    case 0x08:
        if (conn == 2)
        {
            conn = 0;
            ev_conn(HZ/2, 0, conn_kind, conn_mac, conn_name);
        }
        break;
    case 0x09:
        i = find_saved(d);
        if (i >= 0)
        {
            if (conn == 2 && !memcmp(conn_mac, d, 6))
            {
                conn = 0;
                ev_conn(HZ/5, 0, conn_kind, conn_mac, conn_name);
            }
            memmove(&saved[i], &saved[i+1], (nsaved - i - 1)*sizeof(saved[0]));
            nsaved--;
        }
        break;
    case 0x0A:
        nsaved = 0;
        if (conn == 2)
        {
            conn = 0;
            ev_conn(HZ/5, 0, conn_kind, conn_mac, conn_name);
        }
        break;
    case 0x0B:
        if (d[0] != hq)
        {
            hq = d[0];
            hq_pending = 1;
        }
        *p++ = hq_pending;
        break;
    case 0x0C:
        auto_off = (d[0] << 8) | d[1];
        *p++ = auto_off >> 8;
        *p++ = auto_off & 0xFF;
        break;
    case 0x0D:
        hq_pending = 0;
        break;
    case 0x10:
    case 0x11:
    case 0x12:
        if (env("PLAB_FAKE_OLD"))
        {
            reply(cmd, seq, 4, out, 0);
            return;
        }
        if (cmd == 0x11)
            memcpy(sound, d, sizeof(sound));
        else if (cmd == 0x12)
            memcpy(sound, sound_default, sizeof(sound));
        memcpy(p, sound, sizeof(sound));
        p += sizeof(sound);
        break;
    default:
        reply(cmd, seq, 4, out, 0);
        return;
    }
    reply(cmd, seq, 0, out, p - out);
}

bool iap_plab_link_up(void)
{
    return true;
}

int iap_plab_send(const unsigned char *data, int len)
{
    if (len < 2 || len > IAP_PLAB_MAXLEN)
        return -1;
    handle(data, len);
    return 0;
}

int iap_plab_recv(unsigned char *buf, int maxlen)
{
    int i, best = -1, n;

    for (i = 0; i < nq; i++)
        if (TIME_AFTER(current_tick, q[i].due)
            && (best < 0 || TIME_BEFORE(q[i].due, q[best].due)))
            best = i;
    if (best < 0)
        return 0;
    n = MIN(q[best].len, maxlen);
    memcpy(buf, q[best].data, n);
    memmove(&q[best], &q[best+1], (nq - best - 1)*sizeof(q[0]));
    nq--;
    return n;
}

void iap_plab_flush(void)
{
    nq = 0;
}

bool iap_plab_present(void)
{
    static bool started;

    if (!started)
    {
        started = true;
        if (env("PLAB_FAKE_NEW"))
            nsaved = conn = 0;
    }
    return !env("PLAB_FAKE_ABSENT");
}

void iap_plab_ui_open(bool open)
{
    (void)open;
}
