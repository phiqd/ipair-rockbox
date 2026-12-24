/***************************************************************************
 *             __________               __   ___.
 *   Open      \______   \ ____   ____ |  | _\_ |__   _______  ___
 *   Source     |       _//  _ \_/ ___\|  |/ /| __ \ /  _ \  \/  /
 *   Jukebox    |    |   (  <_> )  \___|    < | \_\ (  <_> > <  <
 *   Firmware   |____|_  /\____/ \___  >__|_ \|___  /\____/__/\_ \
 *                     \/            \/     \/    \/            \/
 *
 * PLAB accessory channel: a private iAP lingo used by the iPair and
 * iPair Pro Bluetooth adapters. See PROTOCOL_ROCKBOX.md for the message format.
 *
 * All files in this archive are subject to the GNU General Public License.
 * See the file COPYING in the source tree root for full license agreement.
 *
 * This software is distributed on an "AS IS" basis, WITHOUT WARRANTY OF ANY
 * KIND, either express or implied.
 *
 ****************************************************************************/
#ifndef _IAP_PLAB_H
#define _IAP_PLAB_H

#include <stdbool.h>

/* Lingo ID of the PLAB channel, not used by Apple */
#define IAP_PLAB_LINGO      (0x50)
#define IAP_PLAB_PROTO_VER  (1)
/* Largest message, counted from the command byte (CMD, SEQ, data) */
#define IAP_PLAB_MAXLEN     (64)

/* Called on the iAP thread by iap-core.c */
void iap_handlepkt_plab(const unsigned int len, const unsigned char *buf);
void iap_plab_tx_flush(void);
void iap_plab_periodic(void);
/* The accessory is gone (iap_reset_state(), possibly in interrupt context) */
void iap_plab_reset(void);
/* The accessory identified again: keep the session, resend the volume */
void iap_plab_session_reset(void);
/* SYS_IAP_PLAB_NOTIFY, on the UI thread */
void iap_plab_notify_ui(void);

/* Implemented in iap-core.c */
bool iap_plab_running(void);
void iap_plab_kick(void);

/* For plugins (exported through the plugin API).
 * Messages are passed without the lingo byte: CMD, SEQ, data. */
bool iap_plab_link_up(void);    /* an accessory has sent a sync byte */
int  iap_plab_send(const unsigned char *data, int len);
                                /* 0 ok, <0 not sent */
int  iap_plab_recv(unsigned char *buf, int maxlen);
                                /* length of the oldest message, 0 none */
void iap_plab_flush(void);      /* drop received messages */
bool iap_plab_present(void);    /* the dongle answers on this channel */
void iap_plab_ui_open(bool open);   /* the plugin shows its own messages */

#endif /* _IAP_PLAB_H */
