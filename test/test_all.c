#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/pp_sim.h"

typedef struct {
    pp_sim pp;
    pp_link link;
} rig;

static void rig_init(rig *r) {
    pp_sim_init(&r->pp);
    pp_init(&r->link, pp_sim_transport(&r->pp));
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

int main(void) {
    test_frame();
    test_link_retries();
    test_requires_open();
    puts("ok: 3 testes");
    return 0;
}
