#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/acq_sim.h"
#include "../src/pp_sim.h"

typedef struct {
    pp_sim pp;
    pp_link link;
    acq_sim acq;
    acq_iface iface;
} rig;

static void rig_init(rig *r) {
    pp_sim_init(&r->pp);
    pp_init(&r->link, pp_sim_transport(&r->pp));
    acq_sim_init(&r->acq);
    r->iface = acq_sim_iface(&r->acq);
}

static void test_frame(void) {
    assert(fr_crc16((const uint8_t *)"123456789", 9) == 0x31C3); /* vetor padrao CRC-16/XMODEM */
    uint8_t f[64], d[64];
    int n = fr_build((const uint8_t *)"ABC", 3, f, sizeof f);
    assert(n == 7 && f[0] == FR_SYN && f[4] == FR_ETB);
    assert(fr_parse(f, (size_t)n, d, sizeof d) == 3 && memcmp(d, "ABC", 3) == 0);
    f[2] ^= 1;
    assert(fr_parse(f, (size_t)n, d, sizeof d) == FR_ERR_CRC);
    uint8_t small[3];
    assert(fr_build((const uint8_t *)"ABC", 3, small, sizeof small) == FR_ERR_SMALL);
}

static void test_link_retries(void) {
    rig r;
    rig_init(&r);
    r.pp.corrupt_rx_once = 1; /* comando chega com CRC ruim: pinpad da NAK, host reenvia */
    assert(pp_open(&r.link) == PP_OK);
    r.pp.corrupt_resp_once = 1; /* resposta chega com CRC ruim: host da NAK, pinpad reenvia */
    assert(pp_display(&r.link, "OLA") == PP_OK);
    assert(strcmp(r.pp.display, "OLA") == 0);
}

static void test_requires_open(void) {
    rig r;
    rig_init(&r);
    assert(pp_display(&r.link, "X") == PP_ERR_STATUS); /* pinpad nao aberto */
}

static void test_sale_approved(void) {
    rig r;
    rig_init(&r);
    tef_result res;
    assert(tef_sale(&r.link, &r.iface, "000001", 2500, &res) == TEF_APPROVED);
    assert(strcmp(res.code, "00") == 0 && strcmp(res.auth, "A00001") == 0);
    assert(strcmp(res.masked_pan, "411111******1111") == 0);
    assert(r.pp.finished_approved == 1 && r.pp.open == 0);
    assert(strcmp(r.pp.display, "APROVADA") == 0);
}

static void test_sale_declined(void) {
    rig r;
    rig_init(&r);
    tef_result res;
    assert(tef_sale(&r.link, &r.iface, "000002", 1051, &res) == TEF_DECLINED);
    assert(strcmp(res.code, "51") == 0 && r.acq.approvals == 0);
    assert(r.pp.finished_approved == 0);
}

static void test_no_card(void) {
    rig r;
    rig_init(&r);
    r.pp.no_card = 1;
    tef_result res;
    assert(tef_sale(&r.link, &r.iface, "000003", 500, &res) == TEF_ERR_NOCARD);
    assert(r.acq.n == 0 && r.pp.open == 0); /* nada foi ao adquirente */
}

static void test_lost_response_is_idempotent(void) {
    rig r;
    rig_init(&r);
    r.acq.lose_responses = 1;
    tef_result res;
    assert(tef_sale(&r.link, &r.iface, "000004", 3000, &res) == TEF_APPROVED);
    assert(r.acq.n == 1 && r.acq.approvals == 1); /* o reenvio nao cobrou duas vezes */
}

static void test_comm_failure_undoes(void) {
    rig r;
    rig_init(&r);
    r.acq.lose_responses = 2; /* processou, mas o host nunca soube */
    tef_result res;
    assert(tef_sale(&r.link, &r.iface, "000005", 3000, &res) == TEF_ERR_COMM);
    assert(r.acq.approvals == 0 && r.acq.tx[0].voided == 1); /* desfeita */
}

static void test_pinpad_finish_failure_undoes(void) {
    rig r;
    rig_init(&r);
    r.pp.fail_finish = 1;
    tef_result res;
    assert(tef_sale(&r.link, &r.iface, "000006", 4000, &res) == TEF_UNDONE);
    assert(r.acq.approvals == 0 && r.acq.tx[0].voided == 1);
}

int main(void) {
    test_frame();
    test_link_retries();
    test_requires_open();
    test_sale_approved();
    test_sale_declined();
    test_no_card();
    test_lost_response_is_idempotent();
    test_comm_failure_undoes();
    test_pinpad_finish_failure_undoes();
    puts("ok: 9 testes");
    return 0;
}
