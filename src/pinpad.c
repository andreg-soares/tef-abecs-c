#include "pinpad.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void pp_init(pp_link *pp, pp_transport t) {
    pp->t = t;
    pp->retries = 3;
}

static int send_byte(pp_link *pp, uint8_t b) {
    return pp->t.send(pp->t.ctx, &b, 1) < 0 ? PP_ERR_IO : PP_OK;
}

/* Camada de enlace: envia o quadro ate receber ACK, depois le a resposta e
 * pede reenvio (NAK) se o CRC vier errado. Devolve o tamanho da resposta. */
static int exchange(pp_link *pp, const uint8_t *req, size_t rlen, uint8_t *resp, size_t cap) {
    uint8_t frame[FR_MAX], pkt[FR_MAX];
    int n = fr_build(req, rlen, frame, sizeof frame);
    if (n < 0) return PP_ERR_PROTO;

    int acked = 0;
    for (int a = 0; a < pp->retries && !acked; a++) {
        if (pp->t.send(pp->t.ctx, frame, (size_t)n) < 0) return PP_ERR_IO;
        int r = pp->t.recv(pp->t.ctx, pkt, sizeof pkt);
        if (r < 0) return PP_ERR_IO;
        acked = (r == 1 && pkt[0] == FR_ACK); /* NAK ou timeout: tenta de novo */
    }
    if (!acked) return PP_ERR_IO;

    for (int a = 0; a < pp->retries; a++) {
        int r = pp->t.recv(pp->t.ctx, pkt, sizeof pkt);
        if (r < 0) return PP_ERR_IO;
        if (r == 0) continue;
        int d = fr_parse(pkt, (size_t)r, resp, cap);
        if (d >= 0) return send_byte(pp, FR_ACK) ? PP_ERR_IO : d;
        if (send_byte(pp, FR_NAK)) return PP_ERR_IO;
    }
    return PP_ERR_IO;
}

/* Comando: CMD(3) + tamanho(3 digitos) + parametros.
 * Resposta: CMD(3) + tamanho(3 digitos) + STATUS(3 digitos) + dados. */
static int command(pp_link *pp, const char *cmd, const char *params, char *data, size_t data_cap) {
    uint8_t req[FR_MAX], resp[FR_MAX];
    size_t plen = strlen(params);
    if (plen > 900) return PP_ERR_PROTO;
    int n = snprintf((char *)req, sizeof req, "%s%03zu%s", cmd, plen, params);
    int d = exchange(pp, req, (size_t)n, resp, sizeof resp);
    if (d < 0) return d;

    if (d < 9 || memcmp(resp, cmd, 3) != 0) return PP_ERR_PROTO;
    char lenbuf[4] = {(char)resp[3], (char)resp[4], (char)resp[5], 0};
    if ((size_t)atoi(lenbuf) != (size_t)d - 6) return PP_ERR_PROTO;

    char stat[4] = {(char)resp[6], (char)resp[7], (char)resp[8], 0};
    size_t dl = (size_t)d - 9;
    if (data) {
        if (dl + 1 > data_cap) return PP_ERR_PROTO;
        memcpy(data, resp + 9, dl);
        data[dl] = 0;
    }
    if (strcmp(stat, "000") == 0) return PP_OK;
    return strcmp(stat, "010") == 0 ? PP_ERR_NOCARD : PP_ERR_STATUS;
}

int pp_open(pp_link *pp) { return command(pp, "OPN", "000000000", NULL, 0); }

int pp_display(pp_link *pp, const char *text) { return command(pp, "DSP", text, NULL, 0); }

int pp_get_card(pp_link *pp, long amount_cents, pp_card *card) {
    char params[16], data[32];
    snprintf(params, sizeof params, "%012ld", amount_cents);
    int r = command(pp, "GCR", params, data, sizeof data);
    if (r != PP_OK) return r;
    if (strlen(data) != 13) return PP_ERR_PROTO;
    memcpy(card->bin, data, 6);
    card->bin[6] = 0;
    memcpy(card->last4, data + 6, 4);
    card->last4[4] = 0;
    memcpy(card->brand, data + 10, 3);
    card->brand[3] = 0;
    return PP_OK;
}

int pp_finish(pp_link *pp, int approved) { return command(pp, "FIN", approved ? "1" : "0", NULL, 0); }

int pp_close(pp_link *pp, const char *msg) { return command(pp, "CLO", msg, NULL, 0); }
