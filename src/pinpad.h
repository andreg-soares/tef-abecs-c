#ifndef PINPAD_H
#define PINPAD_H
#include "frame.h"

/* Transporte generico (serial, USB, socket, simulador). send/recv trabalham com
 * um pacote por chamada. recv devolve 0 quando nao ha nada (timeout). */
typedef struct {
    void *ctx;
    int (*send)(void *ctx, const uint8_t *p, size_t n);
    int (*recv)(void *ctx, uint8_t *p, size_t cap);
} pp_transport;

typedef struct {
    pp_transport t;
    int retries; /* tentativas por quadro (NAK/CRC ruim/timeout) */
} pp_link;

/* O pinpad nunca entrega o PAN completo ao host: so BIN e ultimos 4 digitos. */
typedef struct {
    char bin[7];
    char last4[5];
    char brand[4];
} pp_card;

enum {
    PP_OK = 0,
    PP_ERR_IO = -10,     /* transporte ou quadro nao chegou apos as tentativas */
    PP_ERR_PROTO = -11,  /* resposta malformada */
    PP_ERR_STATUS = -12, /* pinpad respondeu com status de erro */
    PP_ERR_NOCARD = -13  /* operacao cancelada ou sem cartao */
};

void pp_init(pp_link *pp, pp_transport t);
int pp_open(pp_link *pp);
int pp_display(pp_link *pp, const char *text);
int pp_get_card(pp_link *pp, long amount_cents, pp_card *card);
int pp_finish(pp_link *pp, int approved);
int pp_close(pp_link *pp, const char *msg);

#endif
