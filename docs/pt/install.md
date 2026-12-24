# Instalar no aparelho

> **O firmware original se perde.** O chip não permite ler o programa gravado, então não dá para fazer backup, e não existe cópia publicada. Só continue se aceitar isso.

O jeito mais fácil é o [instalador do site](https://firmware.moretes.com/putikeeg-cw-pu2tqf/install/), que grava com o seu indicativo.

## Material

- Adaptador USB-serial de 3,3 V (CH340, CP2102, FT232 ou parecido)
- Diodo Schottky 1N5819 ou BAT48
- Resistor de 100 Ω
- Ferro de solda e três fios
- Sem adaptador? Veja como [usar uma ESP32](esp32.md)

## Ligação

![Esquema de ligação](../wiring.pt.svg)

1. Solte a bateria.
2. Ache os dois lugares vazios ao lado dos furos `VCC`, `GND`, `P3.0` e `P3.1`. Um está marcado `100 Ω` e o outro `D1`.
3. Solde o resistor no `100 Ω` e o diodo no `D1`, com a faixa para o lado dos furos.
4. Ligue os três fios.

| Furo da placa | Adaptador |
|---|---|
| `P3.0` | `TX` |
| `P3.1` | `RX` |
| `GND` | `GND` |
| `VCC` | Não ligar |

**Não pule as duas peças.** De fábrica esses lugares vêm vazios, e sem nada ali os furos `P3.0` e `P3.1` não chegam ao chip. O diodo também impede que o adaptador mantenha o chip aceso com o treinador desligado.

Esta foto do projeto original mostra as peças no lugar. O autor soldou os fios nelas em vez de usar os furos.

![Resistor e diodo soldados na placa, foto do projeto original](../fw_download.jpg)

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
