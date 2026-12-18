#include <stdio.h>
#include "../src/acq_sim.h"
#include "../src/pp_sim.h"

static const char *name(tef_status s) {
    switch (s) {
    case TEF_APPROVED: return "APROVADA";
    case TEF_DECLINED: return "NEGADA";
    case TEF_ERR_PINPAD: return "ERRO PINPAD";
    case TEF_ERR_NOCARD: return "SEM CARTAO";
    case TEF_ERR_COMM: return "SEM COMUNICACAO (desfeita)";
    case TEF_UNDONE: return "DESFEITA (pinpad nao confirmou)";
    }
    return "?";
}

static void run(const char *title, pp_sim *pp, acq_sim *acq, const char *nsu, long cents) {
    pp_link link;
    pp_init(&link, pp_sim_transport(pp));
    acq_iface iface = acq_sim_iface(acq);
    tef_result r;
    tef_status s = tef_sale(&link, &iface, nsu, cents, &r);
    printf("%-34s NSU %s  R$ %4ld,%02ld  -> %-30s cod=%s auth=%s cartao=%s\n", title, nsu,
           cents / 100, cents % 100, name(s), r.code, r.auth, r.masked_pan);
}

int main(void) {
    pp_sim pp;
    acq_sim acq;
    acq_sim_init(&acq);

    pp_sim_init(&pp);
    run("venda normal", &pp, &acq, "000001", 2500);

    pp_sim_init(&pp);
    run("saldo insuficiente (final 51)", &pp, &acq, "000002", 1051);

    pp_sim_init(&pp);
    pp.corrupt_resp_once = 1;
    run("CRC ruim no enlace (retry)", &pp, &acq, "000003", 4990);

    pp_sim_init(&pp);
    acq.lose_responses = 1;
    run("resposta perdida (reenvio mesmo NSU)", &pp, &acq, "000004", 3000);

    pp_sim_init(&pp);
    pp.fail_finish = 1;
    run("pinpad falha ao confirmar", &pp, &acq, "000005", 1200);

    printf("\naprovacoes ativas no adquirente: %d\n", acq.approvals);
    return 0;
}
