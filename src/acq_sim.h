#ifndef ACQ_SIM_H
#define ACQ_SIM_H
#include "tef.h"

/* Adquirente simulado: idempotente por NSU. Valor terminado em 51 e negado
 * (saldo insuficiente), como nos cenarios classicos de teste. */
typedef struct {
    struct {
        char nsu[13];
        acq_resp resp;
        int voided;
    } tx[64];
    int n;
    int approvals; /* aprovadas e nao desfeitas */
    int seq;
    int lose_responses; /* perde as proximas N respostas depois de processar */
} acq_sim;

void acq_sim_init(acq_sim *a);
acq_iface acq_sim_iface(acq_sim *a);

#endif
