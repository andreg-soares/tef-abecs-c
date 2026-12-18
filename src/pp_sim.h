#ifndef PP_SIM_H
#define PP_SIM_H
#include "pinpad.h"

/* Simulador de pinpad: fala o mesmo enlace (ACK/NAK + CRC) e permite injetar falhas. */
typedef struct {
    uint8_t q[8][FR_MAX];
    size_t ql[8];
    int head, tail;
    uint8_t last[FR_MAX];
    size_t lastlen;
    int open;
    char display[64];
    int finished_approved; /* -1 = ainda nao finalizado */

    /* injecao de falhas */
    int corrupt_rx_once;   /* corrompe o proximo comando recebido */
    int corrupt_resp_once; /* corrompe a proxima resposta enviada */
    int no_card;           /* GCR responde "operacao cancelada" */
    int fail_finish;       /* FIN falha */
} pp_sim;

void pp_sim_init(pp_sim *s);
pp_transport pp_sim_transport(pp_sim *s);

#endif
