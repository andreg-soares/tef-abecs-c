# tef-abecs-c

[![CI](https://github.com/andreg-soares/tef-abecs-c/actions/workflows/ci.yml/badge.svg)](https://github.com/andreg-soares/tef-abecs-c/actions/workflows/ci.yml)

Núcleo de **TEF em C** sobre um enlace de pinpad no estilo **ABECS**, com simuladores de pinpad e de adquirente. Roda sem hardware e sem rede, e foca no que costuma dar problema na vida real: **CRC ruim no enlace, resposta perdida, cobrança duplicada e pinpad que não confirma.**

```
  App / PDV
     │  tef_sale(nsu, valor)
┌────▼─────────────────────────┐
│ tef.c      orquestração      │  abrir pinpad → ler cartão → autorizar → confirmar/desfazer
├──────────────┬───────────────┤
│ pinpad.c     │ acq_iface     │  comandos OPN DSP GCR FIN CLO  |  authorize / undo
│ frame.c      │ (adquirente)  │  SYN | dados | ETB | CRC16, ACK/NAK, retry
├──────────────┴───────────────┤
│ pp_transport (serial/USB/…)  │  send/recv por pacote
└──────────────────────────────┘
   simuladores: pp_sim.c (pinpad com injeção de falhas) e acq_sim.c (adquirente idempotente)
```

## Rodando

```bash
make test    # 9 testes, com AddressSanitizer e UBSan
make demo
```

Saída do demo:

```
venda normal                       NSU 000001  R$   25,00  -> APROVADA          cod=00 auth=A00001 cartao=411111******1111
saldo insuficiente (final 51)      NSU 000002  R$   10,51  -> NEGADA            cod=51
CRC ruim no enlace (retry)         NSU 000003  R$   49,90  -> APROVADA          (NAK + reenvio)
resposta perdida (mesmo NSU)       NSU 000004  R$   30,00  -> APROVADA          (sem cobrança duplicada)
pinpad falha ao confirmar          NSU 000005  R$   12,00  -> DESFEITA          (desfazimento no adquirente)
```

## Decisões de projeto

- **Transporte plugável:** `pp_transport` são dois ponteiros de função. Trocar o simulador por porta serial é escrever `send`/`recv`.
- **Enlace separado do negócio:** `pinpad.c` cuida de quadro, CRC, ACK/NAK e retry. `tef.c` só vê `pp_open`, `pp_get_card` etc.
- **Idempotência por NSU:** reenviar a autorização com o mesmo NSU devolve a mesma resposta e não cobra de novo.
- **Desfazimento:** se a comunicação com o adquirente falha de vez, ou o pinpad não confirma depois de aprovada, a venda é desfeita.
- **Dado de cartão:** o pinpad entrega só BIN e últimos 4 dígitos. O PAN completo nunca passa pelo host.

## O que NÃO é

É uma demonstração escrita do zero, de propósito simples. **Não** implementa o conjunto completo de comandos ABECS, criptografia, DUKPT, EMV, TEF dedicado nem um adquirente real, e o formato dos comandos (`CMD` + tamanho + parâmetros) é uma versão simplificada. Antes de levar a um dispositivo, confira quadro, CRC e comandos com a especificação ABECS que você usa.

## Estrutura

```
src/frame.c    quadro SYN|dados|ETB|CRC16
src/pinpad.c   enlace + comandos do pinpad
src/pp_sim.c   simulador de pinpad (falhas injetáveis)
src/tef.c      fluxo de venda
src/acq_sim.c  adquirente simulado (idempotente, NSU)
test/          testes
examples/      demo
```

## Próximos passos

Transporte serial real (termios), venda com PIN online, cancelamento por NSU, log de transações em disco com recuperação após queda.

MIT
