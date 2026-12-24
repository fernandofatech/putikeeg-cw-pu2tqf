# Gravar com uma ESP32

Não tem um adaptador USB-serial? Uma placa ESP32 comum resolve, porque ela já traz o conversor USB. O programa que está nela não é apagado.

> **Funcionou.** Em 24/12/2026 gravamos assim o primeiro treinador, com uma ESP32 de conversor CP2102 ligada a um Mac. A gravação levou 19 segundos.

![Os cinco passos da gravação](../wiring-steps.pt.svg)

## Por que não pela USB-C do treinador?

A caixa diz `DC 5V` e é isso mesmo. Os contatos de dados da USB-C não estão ligados a nada, e a placa não tem conversor USB. O caminho até o chip são os furos ao lado do conector da bateria.

## Ligação

![Ligação do treinador com a ESP32](../wiring-esp32.pt.svg)

Primeiro [solde o resistor e o diodo](install.md) nos lugares `100 Ω` e `D1`. Depois ligue três fios:

| Treinador | ESP32 |
|---|---|
| `GND` | `GND` |
| `P3.0` | `RX` |
| `P3.1` | `TX` |
| `VCC` | Não ligar |

`RX` e `TX` parecem trocados, e estão certos. Os nomes são do ponto de vista do chip ESP32, e aqui usamos só o conversor USB, que fica do outro lado desses fios.

## Gravar

1. No [instalador](https://firmware.moretes.com/putikeeg-cw-pu2tqf/install/), preencha seus dados e clique em **Baixar o arquivo com meus dados**.
2. Baixe o [`esp32_flash.py`](https://github.com/fernandofatech/putikeeg-cw-pu2tqf/blob/develop/firmware/tools/esp32_flash.py) e instale o `stcgal`:

        pip install stcgal

3. Conecte a bateria, deixe o treinador desligado e ligue a ESP32 no computador.
4. Teste a ligação. Este comando só identifica o chip, não grava nada:

        python3 esp32_flash.py /dev/cu.usbserial-0001

5. Se apareceu `STC8H3K64S2`, grave. **Isto apaga o firmware original para sempre:**

        python3 esp32_flash.py /dev/cu.usbserial-0001 arquivo.ihx

Nos dois comandos, desligue o treinador, conte até 8 e ligue. Se a tela antiga aparecer, repita. Pode levar várias tentativas. Quando a tela ficar branca ou parada, não toque em nada até o programa terminar.

No Linux a porta parece com `/dev/ttyUSB0`; no Windows, `COM3`.

## Sem o diodo

No nosso aparelho não havia diodo nem resistor à mão, e fizemos duas pontes de solda, uma em cada lugar. Deu certo porque o `esp32_flash.py` baixa a linha nas pausas e deixa o chip desligar. Com outros programas a ponte provavelmente não funciona, e o diodo continua sendo o jeito certo.

Com a ponte, a tela fica meio acesa quando o treinador está desligado e a ESP32 ligada. Isso some quando você tira a ESP32.

## Qual ESP32 serve

- Serve a placa com conversor `CP2102` ou `CH340`, um chip separado perto do USB. Só testamos a `CP2102`.
- Não serve a placa com USB direto no processador, como muitas ESP32-S3 e C3.
- O `esp32_flash.py` mantém a ESP32 parada. Com qualquer outro programa, ligue o pino `EN` ao `GND` dela.

## Cuidados

- Solde e ligue os fios com a bateria solta.
- Deixe a USB-C do treinador sem cabo.
- Use um cabo USB de dados. Muitos só carregam.
- Sem solda, os pinos ficam frouxos nos furos. Prenda bem.
- No fim, desligue o treinador, solte a bateria e tire os fios.
