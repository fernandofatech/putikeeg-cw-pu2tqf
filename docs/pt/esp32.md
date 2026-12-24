# Gravar com uma ESP32

Não tem um adaptador USB-serial? Uma placa ESP32 comum pode fazer esse papel, porque ela já traz o conversor USB na placa.

> **Ainda não confirmado.** Esta ligação foi montada a partir do esquema e das placas reais, mas a primeira gravação com uma ESP32 ainda não foi feita. O [adaptador comum](install.md) é o caminho do projeto original.

## Por que não pela USB-C do treinador?

A caixa diz `DC 5V` e é isso mesmo. No esquema, os contatos de dados da USB-C não estão ligados a nada, e a placa não tem conversor USB. O caminho até o chip são os quatro furos `VCC`, `GND`, `P3.0` e `P3.1`, ao lado do conector da bateria.

## Passo a passo

![Os cinco passos da gravação](../wiring-steps.pt.svg)

## Ligação

> **Correção: só encaixar fios em `P3.0` e `P3.1` não basta.** Na placa `CW_MINI_V2.0D`, esses dois furos passam por dois lugares que vêm vazios de fábrica, um marcado `100` e outro de diodo. Sem peças ali, os furos não chegam ao chip. Solde o resistor de 100 Ω e o diodo **nesses lugares**, com a faixa do diodo para o lado dos furos. Depois ligue os furos direto ao adaptador, sem outras peças no caminho.

![Ligação do treinador com a ESP32](../wiring-esp32.pt.svg)

| Treinador | No caminho | ESP32 |
|---|---|---|
| `GND` | Fio direto | `GND` |
| `P3.0` | Diodo 1N5819 ou BAT48, com a faixa do lado da ESP32 | `RX` |
| `P3.1` | Resistor de 100 Ω | `TX` |
| `VCC` | Não ligar | |

`RX` e `TX` parecem trocados, e estão certos. Os nomes são do ponto de vista do chip ESP32, e aqui usamos só o conversor USB, que fica do outro lado desses fios.

## Qual ESP32 serve

- Serve a placa com conversor `CP2102` ou `CH340`, um chip quadrado ou comprido perto do USB.
- Não serve a placa com USB direto no processador, como muitas ESP32-S3 e C3.
- O programa que está na ESP32 não é apagado. Ela só precisa ficar parada durante a gravação: segure o botão `EN` ou ligue o pino `EN` ao `GND`.

## Cuidados

- Ligue os fios com a bateria solta. Ligue a bateria só no fim, com o treinador desligado.
- Deixe a USB-C do treinador sem cabo.
- Use um cabo micro-USB de dados. Muitos só carregam.
- Os pinos ficam frouxos nos furos sem solda. Prenda bem, porque um mau contato interrompe a gravação.
- O firmware original se perde para sempre. Leia [Instalar no aparelho](install.md) antes.

Com tudo ligado, abra o [instalador](https://firmware.moretes.com/putikeeg-cw-pu2tqf/install/), escolha a porta da ESP32 e ligue o treinador quando a página pedir.
