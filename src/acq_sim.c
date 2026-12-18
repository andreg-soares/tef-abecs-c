#include "acq_sim.h"
#include <stdio.h>
#include <string.h>

void acq_sim_init(acq_sim *a) { memset(a, 0, sizeof *a); }

static int find(acq_sim *a, const char *nsu) {
    for (int i = 0; i < a->n; i++)
        if (strcmp(a->tx[i].nsu, nsu) == 0) return i;
    return -1;
}

static int authorize(void *ctx, const acq_req *req, acq_resp *resp) {
    acq_sim *a = ctx;
    int i = find(a, req->nsu);
    if (i < 0) {
        if (a->n == 64) return -1;
        i = a->n++;
        snprintf(a->tx[i].nsu, sizeof a->tx[i].nsu, "%s", req->nsu);
        acq_resp *r = &a->tx[i].resp;
        r->approved = (req->amount_cents % 100 != 51);
        snprintf(r->code, sizeof r->code, "%s", r->approved ? "00" : "51");
        if (r->approved) {
            snprintf(r->auth, sizeof r->auth, "A%05d", ++a->seq);
            a->approvals++;
        }
    }
    if (a->lose_responses > 0) { /* ja processou, mas a resposta nao volta */
        a->lose_responses--;
        return -1;
    }
    *resp = a->tx[i].resp;
    return 0;
}

static int undo(void *ctx, const char *nsu) {
    acq_sim *a = ctx;
    int i = find(a, nsu);
    if (i >= 0 && !a->tx[i].voided) {
        a->tx[i].voided = 1;
        if (a->tx[i].resp.approved) a->approvals--;
    }
    return 0;
}

acq_iface acq_sim_iface(acq_sim *a) {
    acq_iface i = {a, authorize, undo};
    return i;
}
