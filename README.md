# tef-abecs-c

[![CI](https://github.com/andreg-soares/tef-abecs-c/actions/workflows/ci.yml/badge.svg)](https://github.com/andreg-soares/tef-abecs-c/actions/workflows/ci.yml)

Núcleo de TEF em C. Conversa com um pinpad por um enlace no estilo ABECS (quadro com CRC, ACK/NAK, retry) e com um adquirente. Os dois são simulados, então roda sem hardware.

```
make test
make demo
```

```
venda normal                  R$ 25,00  -> APROVADA
saldo insuficiente (final 51) R$ 10,51  -> NEGADA
CRC ruim no enlace            R$ 49,90  -> APROVADA (NAK e reenvio)
resposta perdida, mesmo NSU   R$ 30,00  -> APROVADA (sem cobrar duas vezes)
pinpad não confirma           R$ 12,00  -> DESFEITA
```

## O que tem

- `frame.c`: quadro `SYN | dados | ETB | CRC16`
- `pinpad.c`: comandos OPN, DSP, GCR, FIN e CLO sobre um transporte com `send`/`recv`
- `tef.c`: abre o pinpad, lê o cartão, autoriza, confirma ou desfaz
- `pp_sim.c` e `acq_sim.c`: simuladores, com falhas que dá para ligar nos testes
- O adquirente é idempotente por NSU, e o host só recebe BIN e últimos 4 dígitos do cartão

## O que não tem

Criptografia, DUKPT, EMV, PIN e o conjunto completo de comandos. O formato dos comandos é simplificado e não foi testado em pinpad real. Confira com a especificação ABECS antes de apontar isso para um dispositivo.

MIT
