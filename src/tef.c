#include "tef.h"
#include <stdio.h>
#include <string.h>

static tef_status finish(pp_link *pp, const char *msg, tef_status st) {
    pp_close(pp, msg); /* melhor esforco: o resultado da venda ja esta decidido */
    return st;
}

tef_status tef_sale(pp_link *pp, const acq_iface *acq, const char *nsu, long amount_cents,
                    tef_result *out) {
    memset(out, 0, sizeof *out);
    if (amount_cents <= 0 || strlen(nsu) > 12) return TEF_ERR_PINPAD;

    if (pp_open(pp) != PP_OK) return TEF_ERR_PINPAD;
    if (pp_display(pp, "INSIRA OU APROXIME") != PP_OK) return finish(pp, "ERRO", TEF_ERR_PINPAD);

    pp_card card;
    int r = pp_get_card(pp, amount_cents, &card);
    if (r == PP_ERR_NOCARD) return finish(pp, "CANCELADO", TEF_ERR_NOCARD);
    if (r != PP_OK) return finish(pp, "ERRO", TEF_ERR_PINPAD);

    snprintf(out->masked_pan, sizeof out->masked_pan, "%s******%s", card.bin, card.last4);

    acq_req req = {.amount_cents = amount_cents};
    snprintf(req.nsu, sizeof req.nsu, "%s", nsu);
    snprintf(req.bin, sizeof req.bin, "%s", card.bin);
    snprintf(req.last4, sizeof req.last4, "%s", card.last4);
    snprintf(req.brand, sizeof req.brand, "%s", card.brand);

    /* A resposta pode se perder depois de o adquirente ja ter processado: reenviar com
     * o mesmo NSU e seguro. Se nem assim chegar, desfaz para nao deixar cobranca solta. */
    acq_resp resp = {0};
    int rc = -1;
    for (int t = 0; t < 2 && rc != 0; t++) rc = acq->authorize(acq->ctx, &req, &resp);
    if (rc != 0) {
        acq->undo(acq->ctx, nsu);
        pp_finish(pp, 0);
        return finish(pp, "SEM COMUNICACAO", TEF_ERR_COMM);
    }

    snprintf(out->code, sizeof out->code, "%s", resp.code);
    if (!resp.approved) {
        pp_finish(pp, 0);
        return finish(pp, "NEGADA", TEF_DECLINED);
    }

    snprintf(out->auth, sizeof out->auth, "%s", resp.auth);
    if (pp_finish(pp, 1) != PP_OK) { /* pinpad nao confirmou: desfaz a aprovacao */
        acq->undo(acq->ctx, nsu);
        return finish(pp, "DESFEITA", TEF_UNDONE);
    }
    return finish(pp, "APROVADA", TEF_APPROVED);
}
