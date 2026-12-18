#include "pp_sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void pp_sim_init(pp_sim *s) {
    memset(s, 0, sizeof *s);
    s->finished_approved = -1;
}

static void push(pp_sim *s, const uint8_t *p, size_t n) {
    memcpy(s->q[s->tail % 8], p, n);
    s->ql[s->tail % 8] = n;
    s->tail++;
}

static size_t reply(char *out, size_t cap, const char *cmd, const char *stat, const char *extra) {
    int n = snprintf(out, cap, "%s%03zu%s%s", cmd, 3 + strlen(extra), stat, extra);
    return (size_t)n;
}

static size_t handle(pp_sim *s, const uint8_t *d, size_t n, char *out, size_t cap) {
    char cmd[4] = {0};
    if (n < 6) return reply(out, cap, "ERR", "099", "");
    memcpy(cmd, d, 3);
    char lenbuf[4] = {(char)d[3], (char)d[4], (char)d[5], 0};
    size_t plen = (size_t)atoi(lenbuf);
    if (n != 6 + plen) return reply(out, cap, cmd, "099", "");
    const char *params = (const char *)d + 6;

    if (strcmp(cmd, "OPN") == 0) {
        s->open = 1;
        s->finished_approved = -1;
        return reply(out, cap, cmd, "000", "");
    }
    if (!s->open) return reply(out, cap, cmd, "020", "");

    if (strcmp(cmd, "DSP") == 0) {
        snprintf(s->display, sizeof s->display, "%.*s", (int)plen, params);
        return reply(out, cap, cmd, "000", "");
    }
    if (strcmp(cmd, "GCR") == 0) {
        if (s->no_card) return reply(out, cap, cmd, "010", "");
        return reply(out, cap, cmd, "000", "4111111111VIS"); /* BIN + ultimos 4 + bandeira */
    }
    if (strcmp(cmd, "FIN") == 0) {
        if (s->fail_finish) return reply(out, cap, cmd, "010", "");
        s->finished_approved = (plen == 1 && params[0] == '1');
        return reply(out, cap, cmd, "000", "");
    }
    if (strcmp(cmd, "CLO") == 0) {
        snprintf(s->display, sizeof s->display, "%.*s", (int)plen, params);
        s->open = 0;
        return reply(out, cap, cmd, "000", "");
    }
    return reply(out, cap, cmd, "099", "");
}

static int sim_send(void *ctx, const uint8_t *p, size_t n) {
    pp_sim *s = ctx;
    if (n == 1) {
        if (p[0] == FR_NAK && s->lastlen) push(s, s->last, s->lastlen); /* reenvia a ultima resposta */
        return 0;
    }
    uint8_t buf[FR_MAX], data[FR_MAX];
    if (n > sizeof buf) return -1;
    memcpy(buf, p, n);
    if (s->corrupt_rx_once) {
        s->corrupt_rx_once = 0;
        buf[n / 2] ^= 0x01;
    }
    int d = fr_parse(buf, n, data, sizeof data);
    if (d < 0) {
        uint8_t nak = FR_NAK;
        push(s, &nak, 1);
        return 0;
    }
    uint8_t ack = FR_ACK;
    push(s, &ack, 1);

    char out[FR_MAX];
    size_t ol = handle(s, data, (size_t)d, out, sizeof out);
    int fl = fr_build((const uint8_t *)out, ol, s->last, sizeof s->last);
    s->lastlen = (size_t)fl;
    uint8_t wire[FR_MAX];
    memcpy(wire, s->last, s->lastlen);
    if (s->corrupt_resp_once) {
        s->corrupt_resp_once = 0;
        wire[s->lastlen / 2] ^= 0x01;
    }
    push(s, wire, s->lastlen);
    return 0;
}

static int sim_recv(void *ctx, uint8_t *p, size_t cap) {
    pp_sim *s = ctx;
    if (s->head == s->tail) return 0;
    size_t n = s->ql[s->head % 8];
    if (n > cap) return -1;
    memcpy(p, s->q[s->head % 8], n);
    s->head++;
    return (int)n;
}

pp_transport pp_sim_transport(pp_sim *s) {
    pp_transport t = {s, sim_send, sim_recv};
    return t;
}
