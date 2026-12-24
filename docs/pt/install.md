# Instalar no aparelho

> **O firmware original se perde.** O chip não permite ler o programa gravado, então não dá para fazer backup, e não existe cópia publicada. Só continue se aceitar isso.

O jeito mais fácil é o [instalador do site](https://firmware.moretes.com/putikeeg-cw-pu2tqf/install/), que grava com o seu indicativo.

## Material

- Adaptador USB-serial (CH340, CP2102, FT232 ou parecido)
- Diodo Schottky 1N5819 ou BAT48
- Resistor de 100 Ω
- Sem adaptador? Veja como [usar uma ESP32](esp32.md)
- Fios finos e ferro de solda, ou garras de teste

## Ligação

> **Correção: só encaixar fios em `P3.0` e `P3.1` não basta.** Na placa `CW_MINI_V2.0D`, esses dois furos passam por dois lugares que vêm vazios de fábrica, um marcado `100` e outro de diodo. Sem peças ali, os furos não chegam ao chip. Solde o resistor de 100 Ω e o diodo **nesses lugares**, com a faixa do diodo para o lado dos furos. Depois ligue os furos direto ao adaptador, sem outras peças no caminho.

![Esquema de ligação](../wiring.pt.svg)

| Furo da placa | No caminho | Adaptador |
|---|---|---|
| `P3.0` | Diodo, com a faixa virada para o adaptador | `TX` |
| `P3.1` | Resistor de 100 Ω | `RX` |
| `GND` | Fio direto | `GND` |
| `VCC` | Não ligar | |

![Fios na placa, foto do projeto original](../fw_download.jpg)

## Pelo navegador

1. Use Chrome ou Edge num computador.
2. Deixe o treinador desligado e o adaptador no USB.
3. Preencha seus dados, marque o aviso e clique em **Instalar**.
4. Escolha a porta do adaptador.
5. Ligue o treinador quando a página pedir.
6. Espere o "Pronto!" e desligue e ligue o aparelho.

## Pela linha de comando

```sh
pip install stcgal
./firmware/flash.sh /dev/ttyUSB0
```

No macOS a porta parece com `/dev/cu.usbserial-110`; no Windows, `COM3`. Ligue o treinador quando o `stcgal` disser que está esperando.

Se a gravação parar no meio, repita. O gravador fica numa área do chip que não se apaga.
