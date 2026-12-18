#ifndef FRAME_H
#define FRAME_H
#include <stddef.h>
#include <stdint.h>

/* Quadro no estilo do protocolo de pinpad ABECS:
 *   SYN | dados | ETB | CRC16 (2 bytes, big-endian)
 * CRC-16/CCITT (poly 0x1021, init 0) sobre dados + ETB.
 * Confira os detalhes contra a especificacao ABECS que voce usa. */
#define FR_SYN 0x16
#define FR_ETB 0x17
#define FR_ACK 0x06
#define FR_NAK 0x15
#define FR_MAX 1024

enum { FR_ERR_SMALL = -1, FR_ERR_FORMAT = -2, FR_ERR_CRC = -3 };

uint16_t fr_crc16(const uint8_t *buf, size_t len);

/* Monta o quadro. Retorna o tamanho ou erro. */
int fr_build(const uint8_t *data, size_t len, uint8_t *out, size_t out_cap);

/* Valida o quadro e copia os dados. Retorna o tamanho dos dados ou erro. */
int fr_parse(const uint8_t *frame, size_t len, uint8_t *out, size_t out_cap);

#endif
