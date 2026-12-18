#include "frame.h"
#include <string.h>

uint16_t fr_crc16(const uint8_t *buf, size_t len) {
    uint16_t crc = 0;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)buf[i] << 8;
        for (int b = 0; b < 8; b++)
            crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
    }
    return crc;
}

int fr_build(const uint8_t *data, size_t len, uint8_t *out, size_t out_cap) {
    if (out_cap < len + 4) return FR_ERR_SMALL;
    out[0] = FR_SYN;
    memcpy(out + 1, data, len);
    out[1 + len] = FR_ETB;
    uint16_t crc = fr_crc16(out + 1, len + 1);
    out[2 + len] = (uint8_t)(crc >> 8);
    out[3 + len] = (uint8_t)(crc & 0xFF);
    return (int)(len + 4);
}

int fr_parse(const uint8_t *frame, size_t len, uint8_t *out, size_t out_cap) {
    if (len < 4 || frame[0] != FR_SYN || frame[len - 3] != FR_ETB) return FR_ERR_FORMAT;
    size_t dlen = len - 4;
    uint16_t want = (uint16_t)((frame[len - 2] << 8) | frame[len - 1]);
    if (fr_crc16(frame + 1, dlen + 1) != want) return FR_ERR_CRC;
    if (out_cap < dlen) return FR_ERR_SMALL;
    memcpy(out, frame + 1, dlen);
    return (int)dlen;
}
