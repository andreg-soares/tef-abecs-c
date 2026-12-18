#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/frame.h"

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

int main(void) {
    test_frame();
    puts("ok: 1 testes");
    return 0;
}
