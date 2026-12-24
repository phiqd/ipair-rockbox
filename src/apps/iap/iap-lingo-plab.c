/***************************************************************************
 *             __________               __   ___.
 *   Open      \______   \ ____   ____ |  | _\_ |__   _______  ___
 *   Source     |       _//  _ \_/ ___\|  |/ /| __ \ /  _ \  \/  /
 *   Jukebox    |    |   (  <_> )  \___|    < | \_\ (  <_> > <  <
 *   Firmware   |____|_  /\____/ \___  >__|_ \|___  /\____/__/\_ \
 *                     \/            \/     \/    \/            \/
 *
 * PLAB accessory channel (lingo 0x50) for the iPair Bluetooth adapters.
 *
 * The core mostly moves messages: received ones go into a small queue that
 * the ipair plugin reads, messages from the plugin are queued here and
 * sent by the iAP thread, which owns the TX buffer.
 *
 * Handled here, without the plugin:
 * - HELLO from the accessory is answered, so the dongle can tell a PLAB
 *   build.
 * - Volume: once the dongle has spoken on this channel, every change of
 *   the player volume (the wheel) is sent as VOLUME, and VOLUME events
 *   from the dongle (its buttons, the headset) set the player volume.
 * - Presence: while the dongle is there, a HELLO with SEQ 0xFF is sent
 *   every few seconds and its answer kept here. No answer for a while
 *   means the dongle was unplugged or turned off (most iPods cannot see
 *   the dock being unplugged).
 * - Notifications: plugged, unplugged, headset connected/disconnected
 *   show as a splash wherever the user is, unless the plugin is open.
 *
 * Rockbox threads are cooperative and none of the functions below block,
 * so the queues need no locking. The UART interrupt never touches them.
 *
 * All files in this archive are subject to the GNU General Public License.
 * See the file COPYING in the source tree root for full license agreement.
 *
 * This software is distributed on an "AS IS" basis, WITHOUT WARRANTY OF ANY
 * KIND, either express or implied.
 *
 ****************************************************************************/
#include "iap-core.h"
#include "iap-plab.h"
#include "iap-plab-lang.h"
#include "system.h"
#include "settings.h"
#include "sound.h"
#include "misc.h"
#include <stdio.h>
#include "button.h"
#include "splash.h"

#define PLAB_CMD_HELLO      (0x01)
#define PLAB_CMD_VOLUME     (0x21)  /* iPod -> dongle, no reply */
#define PLAB_EV_VOLUME      (0xC4)  /* dongle -> iPod */
#define PLAB_REPLY          (0x80)
#define PLAB_ST_OK          (0x00)
#define PLAB_CAP_VOLUME     (0x01)  /* caps in our HELLO reply */
#define PLAB_EV_CONN_STATE  (0xC0)
#define PLAB_SEQ_CORE       (0xFF)  /* keepalive, answered to the core */

/* The dongle has spoken on this channel since it was plugged in */
static volatile bool plab_active = false;

#define PING_TICKS          (HZ*1)
#define GONE_TICKS          (HZ*5)  /* no answer: unplugged or off */
/* After that, keep asking slowly for a while. The dongle may be fine (it
 * was only busy) and has no way to know that we gave up on it. */
#define PROBE_TICKS         (HZ*2)
#define PROBE_FOR           (HZ*300)
/* The dongle may go quiet on purpose: restarting, starting Wi-Fi */
#define GRACE_RESTART       (HZ*20)
#define GRACE_WIFI          (HZ*8)

static long plab_last_rx;           /* tick of the last packet */
static long plab_grace_until;       /* allow silence until then */
static long plab_next_ping;
static bool plab_probing;           /* gone, still asking slowly */
static long plab_next_probe;
static long plab_probe_end;
static int plab_proto = 1;
static bool plab_ui_open;           /* the plugin shows its own messages */
static int plab_conn = -1;          /* last connection state seen */
static char plab_notify_text[64];
static volatile bool plab_clear_pending = false;
static volatile long plab_clear_at;

/* A message in the language that Rockbox is set to */
static const char *msg(int id)
{
    unsigned i = ARRAYLEN(messages);

    while (--i && strcmp((const char *)global_settings.lang_file,
                         messages[i].file)) ;
    return messages[i].text[id];
}

/* Show text as a splash on the UI thread */
static void notify(const char *line1, const char *line2)
{
    if (plab_ui_open)
        return;
    snprintf(plab_notify_text, sizeof(plab_notify_text), "%s%s%s",
             line1, line2[0] ? "\n" : "", line2);
    button_queue_post(SYS_IAP_PLAB_NOTIFY, 0);
}

void iap_plab_notify_ui(void)
{
    if (plab_notify_text[0])
    {
        /* Draw and return at once: any key repaints the screen over it,
         * otherwise iap_plab_periodic() asks for a repaint after 2.5 s */
        splash(0, plab_notify_text);
        plab_clear_at = current_tick + HZ*5/2;
        plab_clear_pending = true;
    }
    plab_notify_text[0] = '\0';
}

bool iap_plab_present(void)
{
    return plab_active;
}

void iap_plab_ui_open(bool open)
{
    plab_ui_open = open;
}

/* A connection state from the dongle: tell the user about changes */
static void conn_state(const unsigned char *buf, unsigned int len)
{
    /* lingo cmd seq conn [kind] mac[6] name */
    unsigned int name = (plab_proto >= 2) ? 11 : 10;
    char dev[33];
    unsigned int i;
    int conn;

    if (len < name)
        return;
    conn = buf[3];
    for (i = 0; i + name < len && i < sizeof(dev) - 1 && buf[name + i]; i++)
        dev[i] = buf[name + i];
    dev[i] = '\0';

    if (conn == 2 && plab_conn != 2)
        notify(msg(MSG_CONNECTED), dev);
    else if (conn != 2 && plab_conn == 2 && conn != 1)
        notify(msg(MSG_DISCONNECTED), dev);
    plab_conn = conn;
}

/* The volume last sent to or set by the dongle, VOL_UNSENT to resend */
#define VOL_UNSENT          (-32768)
static int plab_volume = VOL_UNSENT;

#define PLAB_RX_SLOTS       (16)    /* a scan can deliver results in bursts */
#define PLAB_TX_SLOTS       (4)

struct plab_msg {
    unsigned char len;
    unsigned char data[IAP_PLAB_MAXLEN];
};

static struct plab_msg plab_rx[PLAB_RX_SLOTS];
static struct plab_msg plab_tx[PLAB_TX_SLOTS];
static unsigned int rx_head, rx_tail;   /* free running counters */
static unsigned int tx_head, tx_tail;

/* Volume as attenuation below the user's volume limit, in 0.5 dB steps,
 * 0xFF for mute */
static unsigned char volume_attenuation(int volume)
{
    int div = 1, att;
    int i;

    if (volume <= sound_min(SOUND_VOLUME))
        return 0xFF;
    for (i = sound_numdecimals(SOUND_VOLUME); i > 0; i--)
        div *= 10;

    att = (MIN(global_settings.volume_limit, sound_max(SOUND_VOLUME))
           - volume) * 2 / div;
    return MAX(0, MIN(att, 0xFE));
}

/* The accessory identified itself again (the dongle does that whenever the
 * iPod answered late). That is not a new accessory: keep the session and
 * only send the volume again. Dropping it would stop the keepalive, and
 * the dongle has no way to know. */
void iap_plab_session_reset(void)
{
    plab_volume = VOL_UNSENT;
}

void iap_plab_reset(void)
{
    plab_active = false;
    plab_probing = false;
    plab_volume = VOL_UNSENT;
    plab_conn = -1;
}

/* Every iAP tick: keep track of the dongle, send volume changes */
void iap_plab_periodic(void)
{
    int volume = global_status.volume;

    /* Take a notification off the screen if no key did it already */
    if (plab_clear_pending && TIME_AFTER(current_tick, plab_clear_at))
    {
        plab_clear_pending = false;
        button_queue_post(BUTTON_REDRAW, 0);
    }

    if (!plab_active)
    {
        /* Gone, but maybe only busy: any answer brings it back */
        if (plab_probing)
        {
            if (TIME_AFTER(current_tick, plab_probe_end))
                plab_probing = false;
            else if (TIME_AFTER(current_tick, plab_next_probe))
            {
                plab_next_probe = current_tick + PROBE_TICKS;
                IAP_TX_INIT(IAP_PLAB_LINGO, PLAB_CMD_HELLO);
                IAP_TX_PUT(PLAB_SEQ_CORE);
                IAP_TX_PUT(IAP_PLAB_PROTO_VER);
                iap_send_tx();
            }
        }
        return;
    }

    if (TIME_AFTER(current_tick, plab_last_rx + GONE_TICKS)
        && TIME_AFTER(current_tick, plab_grace_until))
    {
        iap_plab_reset();
        plab_probing = true;
        plab_next_probe = current_tick + PROBE_TICKS;
        plab_probe_end = current_tick + PROBE_FOR;
        notify(msg(MSG_UNPLUGGED), "");
        return;
    }
    if (TIME_AFTER(current_tick, plab_next_ping))
    {
        plab_next_ping = current_tick + PING_TICKS;
        IAP_TX_INIT(IAP_PLAB_LINGO, PLAB_CMD_HELLO);
        IAP_TX_PUT(PLAB_SEQ_CORE);
        IAP_TX_PUT(IAP_PLAB_PROTO_VER);
        iap_send_tx();
        return;
    }

    if (volume == plab_volume)
        return;

    IAP_TX_INIT(IAP_PLAB_LINGO, PLAB_CMD_VOLUME);
    IAP_TX_PUT(0x00);                       /* seq: notification */
    IAP_TX_PUT(iap_volume_to_ui_byte(volume));
    IAP_TX_PUT(volume_attenuation(volume));
    iap_send_tx();
    plab_volume = volume;
}

/* buf points to the lingo byte, len counts it */
void iap_handlepkt_plab(const unsigned int len, const unsigned char *buf)
{
    struct plab_msg *m;

    /* lingo, cmd and seq at least */
    if (len < 3 || (len - 1) > IAP_PLAB_MAXLEN)
        return;

    if (!plab_active)
    {
        plab_active = true;
        plab_probing = false;
        plab_next_ping = current_tick + PING_TICKS;
        plab_grace_until = current_tick;
        plab_conn = -1;
        notify(msg(MSG_PLUGGED), "");
    }
    plab_last_rx = current_tick;

    /* The answer to our keepalive: the dongle's protocol version */
    if (buf[1] == (PLAB_CMD_HELLO | PLAB_REPLY) && buf[2] == PLAB_SEQ_CORE)
    {
        if (len >= 5 && buf[3] == PLAB_ST_OK)
            plab_proto = buf[4];
        return;
    }

    if (buf[1] == PLAB_CMD_HELLO)
    {
        /* the dongle tells its version too */
        if (len >= 4)
            plab_proto = buf[3];
        /* HELLO from the accessory: we are a PLAB build */
        IAP_TX_INIT(IAP_PLAB_LINGO, PLAB_CMD_HELLO | PLAB_REPLY);
        IAP_TX_PUT(buf[2]);                 /* seq */
        IAP_TX_PUT(PLAB_ST_OK);
        IAP_TX_PUT(IAP_PLAB_PROTO_VER);
        IAP_TX_PUT_STRING("rockbox-plab");
        IAP_TX_PUT(PLAB_CAP_VOLUME);
        iap_send_tx();
        /* a (re)started dongle wants the current volume */
        plab_volume = VOL_UNSENT;
        return;
    }

    if (buf[1] == PLAB_EV_VOLUME)
    {
        /* lingo cmd seq ui_level */
        if (len >= 4)
        {
            int volume = iap_byte_to_volume(buf[3]);

            if (volume != global_status.volume)
            {
                global_status.volume = volume;
                setvol();
            }
            /* it came from the dongle, do not send it back */
            plab_volume = global_status.volume;
        }
        return;
    }

    if (buf[1] == PLAB_EV_CONN_STATE)
        conn_state(buf, len);
    else if (buf[1] == (PLAB_CMD_HELLO | PLAB_REPLY) && len >= 5
             && buf[3] == PLAB_ST_OK)
        plab_proto = buf[4];    /* the plugin's HELLO */

    /* Drop the oldest message rather than the newest */
    if (rx_head - rx_tail >= PLAB_RX_SLOTS)
        rx_tail++;

    m = &plab_rx[rx_head % PLAB_RX_SLOTS];
    m->len = len - 1;
    memcpy(m->data, buf + 1, len - 1);
    rx_head++;
}

void iap_plab_tx_flush(void)
{
    while (tx_tail != tx_head)
    {
        struct plab_msg *m = &plab_tx[tx_tail % PLAB_TX_SLOTS];

        iap_txnext = iap_txpayload;
        IAP_TX_PUT(IAP_PLAB_LINGO);
        IAP_TX_PUT_DATA(m->data, m->len);
        iap_send_tx();
        tx_tail++;
    }
}

bool iap_plab_link_up(void)
{
    return iap_plab_running();
}

int iap_plab_send(const unsigned char *data, int len)
{
    struct plab_msg *m;

    if (len < 2 || len > IAP_PLAB_MAXLEN)
        return -1;
    if (!iap_plab_running())
        return -2;
    if (tx_head - tx_tail >= PLAB_TX_SLOTS)
        return -3;

    /* commands after which the dongle is busy for a while */
    if (data[0] == 0x0D)                        /* RESTART */
        plab_grace_until = current_tick + GRACE_RESTART;
    else if (data[0] == 0x0E && len >= 3 && data[2] != 2) /* WIFI on/off */
        plab_grace_until = current_tick + GRACE_WIFI;

    m = &plab_tx[tx_head % PLAB_TX_SLOTS];
    m->len = len;
    memcpy(m->data, data, len);
    tx_head++;

    iap_plab_kick();
    return 0;
}

int iap_plab_recv(unsigned char *buf, int maxlen)
{
    struct plab_msg *m;
    int n;

    if (rx_tail == rx_head)
        return 0;

    m = &plab_rx[rx_tail % PLAB_RX_SLOTS];
    n = MIN((int)m->len, maxlen);
    memcpy(buf, m->data, n);
    rx_tail++;
    return n;
}

void iap_plab_flush(void)
{
    rx_tail = rx_head;
}
