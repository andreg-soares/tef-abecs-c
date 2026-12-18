#ifndef TEF_H
#define TEF_H
#include "pinpad.h"

/* Interface do adquirente (rede, host autorizador). authorize e undo devolvem 0 em
 * sucesso e <0 em falha de comunicacao. */
typedef struct {
    char nsu[13];
    long amount_cents;
    char bin[7];
    char last4[5];
    char brand[4];
} acq_req;

typedef struct {
    int approved;
    char code[3];  /* "00" aprovada, "51" saldo insuficiente, ... */
    char auth[7];  /* codigo de autorizacao */
} acq_resp;

typedef struct {
    void *ctx;
    int (*authorize)(void *ctx, const acq_req *req, acq_resp *resp);
    int (*undo)(void *ctx, const char *nsu); /* desfazimento */
} acq_iface;

typedef enum {
    TEF_APPROVED = 0,
    TEF_DECLINED = 1,
    TEF_ERR_PINPAD = -1,
    TEF_ERR_NOCARD = -2,
    TEF_ERR_COMM = -3,
    TEF_UNDONE = -4 /* aprovada no adquirente, mas desfeita porque o pinpad falhou */
} tef_status;

typedef struct {
    char code[3];
    char auth[7];
    char masked_pan[17]; /* BIN + ****** + ultimos 4 */
} tef_result;

/* Uma venda a vista. O NSU identifica a transacao: repetir o mesmo NSU nao pode
 * cobrar duas vezes (o adquirente deve ser idempotente). */
tef_status tef_sale(pp_link *pp, const acq_iface *acq, const char *nsu, long amount_cents,
                    tef_result *out);

#endif
