/* ancs.c - see ancs.h. Protocol: Apple "ANCS Specification" (Notification Source / Control Point / Data Source). */
#include "ancs.h"

#include <string.h>

static uint32_t get32le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put32le(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void parser_reset(ancs_t *a)
{
    a->ds_hdr_n = 0;
    a->ds_attr_hdr_n = 0;
    a->ds_attr_left = 0;
    a->ds_attrs_done = 0;
    a->title_len = 0;
    a->app_id_len = 0;
}

void ancs_init(ancs_t *a, const ancs_cb_t *cb)
{
    memset(a, 0, sizeof *a);
    a->cb = *cb;
}

void ancs_reset(ancs_t *a)
{
    ancs_cb_t cb = a->cb;
    ancs_init(a, &cb);
}

/* ---- queue -------------------------------------------------------------------------------- */
static void enqueue(ancs_t *a, uint32_t uid, uint8_t category)
{
    if (a->q_count >= ANCS_QUEUE) {
        return; /* full: drop (alerts are best-effort) */
    }
    uint8_t i = (uint8_t)((a->q_head + a->q_count) % ANCS_QUEUE);
    a->queue[i].uid = uid;
    a->queue[i].category = category;
    a->q_count++;
}

static void dequeue_uid(ancs_t *a, uint32_t uid)
{
    ancs_pending_t keep[ANCS_QUEUE];
    uint8_t n = 0;
    for (uint8_t k = 0; k < a->q_count; k++) {
        const ancs_pending_t *p = &a->queue[(a->q_head + k) % ANCS_QUEUE];
        if (p->uid != uid) {
            keep[n++] = *p;
        }
    }
    a->q_head = 0;
    a->q_count = n;
    memcpy(a->queue, keep, n * sizeof keep[0]);
}

/* ---- Notification Source ------------------------------------------------------------------ */
void ancs_on_notification_source(ancs_t *a, const uint8_t *d, uint16_t len, uint32_t now_ms)
{
    (void)now_ms;
    if (len < 8) {
        return;
    }
    uint8_t evt = d[0];
    uint8_t flags = d[1];
    uint8_t cat = d[2];
    uint32_t uid = get32le(&d[4]);

    if (evt == ANCS_EVT_REMOVED) {
        dequeue_uid(a, uid);
        if (a->call_active && a->call_uid == uid) {
            a->call_active = false;
            if (a->cb.on_call_dismissed) {
                a->cb.on_call_dismissed(a->cb.ctx, uid);
            }
        }
        return;
    }
    if (evt != ANCS_EVT_ADDED || (flags & ANCS_FLAG_PRE_EXISTING)) {
        return;
    }
    switch (cat) {
    case ANCS_CAT_INCOMING_CALL:
        a->call_active = true;
        a->call_uid = uid;
        enqueue(a, uid, cat);
        break;
    case ANCS_CAT_MISSED_CALL:
    case ANCS_CAT_SOCIAL:
        enqueue(a, uid, cat);
        break;
    default:
        break;
    }
}

/* ---- Control Point ------------------------------------------------------------------------ */
uint16_t ancs_build_get_attrs(uint8_t *buf, uint32_t uid, bool with_app_id, uint16_t title_max)
{
    uint16_t n = 0;
    buf[n++] = ANCS_CMD_GET_NOTIF_ATTRS;
    put32le(&buf[n], uid);
    n += 4;
    if (with_app_id) {
        buf[n++] = ANCS_ATTR_APP_ID;
    }
    buf[n++] = ANCS_ATTR_TITLE;
    buf[n++] = (uint8_t)title_max;
    buf[n++] = (uint8_t)(title_max >> 8);
    return n;
}

void ancs_on_cp_write_done(ancs_t *a, uint8_t att_status)
{
    a->cp_write_pending = false;
    if (att_status != 0 && a->busy) {
        /* e.g. 0xA2 invalid parameter: the notification is already gone. Drop it. */
        a->busy = false;
        parser_reset(a);
    }
}

void ancs_task(ancs_t *a, uint32_t now_ms)
{
    if (a->busy) {
        if ((uint32_t)(now_ms - a->req_ms) > ANCS_REPLY_TIMEOUT_MS) {
            a->busy = false;
            parser_reset(a);
        }
        return;
    }
    if (a->q_count == 0 || a->cp_write_pending || a->cb.write_cp == NULL) {
        return;
    }
    ancs_pending_t next = a->queue[a->q_head];
    bool with_app = (next.category == ANCS_CAT_SOCIAL);
    uint8_t buf[12];
    uint16_t n = ancs_build_get_attrs(buf, next.uid, with_app, ANCS_TITLE_MAX);
    if (!a->cb.write_cp(a->cb.ctx, buf, n)) {
        return; /* GATT busy: retry next tick */
    }
    a->q_head = (uint8_t)((a->q_head + 1u) % ANCS_QUEUE);
    a->q_count--;
    a->cur = next;
    a->want_attrs = with_app ? 2u : 1u;
    a->busy = true;
    a->cp_write_pending = true;
    a->req_ms = now_ms;
    parser_reset(a);
}

bool ancs_decline_call(ancs_t *a)
{
    if (!a->call_active || a->cp_write_pending || a->cb.write_cp == NULL) {
        return false;
    }
    uint8_t buf[6] = { ANCS_CMD_PERFORM_ACTION };
    put32le(&buf[1], a->call_uid);
    buf[5] = ANCS_ACTION_NEGATIVE;
    if (!a->cb.write_cp(a->cb.ctx, buf, sizeof buf)) {
        return false;
    }
    a->cp_write_pending = true;
    return true;
}

/* ---- Data Source -------------------------------------------------------------------------- */
static void deliver(ancs_t *a)
{
    if (a->cb.on_alert == NULL) {
        return;
    }
    switch (a->cur.category) {
    case ANCS_CAT_INCOMING_CALL:
        if (a->call_active && a->call_uid == a->cur.uid) { /* still ringing */
            a->cb.on_alert(a->cb.ctx, ANCS_ALERT_INCOMING_CALL, a->title, a->title_len, a->cur.uid);
        }
        break;
    case ANCS_CAT_MISSED_CALL:
        a->cb.on_alert(a->cb.ctx, ANCS_ALERT_MISSED_CALL, a->title, a->title_len, a->cur.uid);
        break;
    case ANCS_CAT_SOCIAL:
        if (a->app_id_len == sizeof ANCS_APPID_MESSAGES - 1u &&
            memcmp(a->app_id, ANCS_APPID_MESSAGES, a->app_id_len) == 0) {
            a->cb.on_alert(a->cb.ctx, ANCS_ALERT_TEXT, a->title, a->title_len, a->cur.uid);
        }
        break;
    default:
        break;
    }
}

static void store_attr_byte(ancs_t *a, uint8_t b)
{
    if (a->ds_attr_id == ANCS_ATTR_TITLE) {
        if (a->title_len < ANCS_TITLE_MAX) {
            a->title[a->title_len++] = (char)b;
        }
    } else if (a->ds_attr_id == ANCS_ATTR_APP_ID) {
        if (a->app_id_len < ANCS_APPID_MAX) {
            a->app_id[a->app_id_len++] = (char)b;
        }
    }
}

static void attr_finished(ancs_t *a)
{
    a->ds_attr_hdr_n = 0;
    if (++a->ds_attrs_done >= a->want_attrs) {
        a->busy = false;
        deliver(a);
        parser_reset(a);
    }
}

void ancs_on_data_source(ancs_t *a, const uint8_t *d, uint16_t len, uint32_t now_ms)
{
    (void)now_ms;
    for (uint16_t i = 0; i < len; i++) {
        if (!a->busy) {
            return; /* unsolicited / late data */
        }
        uint8_t b = d[i];

        if (a->ds_hdr_n < sizeof a->ds_hdr) {
            a->ds_hdr[a->ds_hdr_n++] = b;
            if (a->ds_hdr_n == sizeof a->ds_hdr) {
                if (a->ds_hdr[0] != ANCS_CMD_GET_NOTIF_ATTRS || get32le(&a->ds_hdr[1]) != a->cur.uid) {
                    /* Reply to something else (e.g. a timed-out request): drop this notification. */
                    a->ds_hdr_n = 0;
                    return;
                }
            }
            continue;
        }
        if (a->ds_attr_hdr_n < sizeof a->ds_attr_hdr) {
            a->ds_attr_hdr[a->ds_attr_hdr_n++] = b;
            if (a->ds_attr_hdr_n == sizeof a->ds_attr_hdr) {
                a->ds_attr_id = a->ds_attr_hdr[0];
                a->ds_attr_left = (uint16_t)(a->ds_attr_hdr[1] | (a->ds_attr_hdr[2] << 8));
                if (a->ds_attr_left == 0) {
                    attr_finished(a);
                }
            }
            continue;
        }
        store_attr_byte(a, b);
        if (--a->ds_attr_left == 0) {
            attr_finished(a);
        }
    }
}
