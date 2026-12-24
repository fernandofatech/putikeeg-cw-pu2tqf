# CW Trainer do PU2TQF

[English](README.md) · **[Site](https://firmware.moretes.com/putikeeg-cw-pu2tqf/)** · [Curso grátis](https://firmware.moretes.com/putikeeg-cw-pu2tqf/course/) · [Instalar](https://firmware.moretes.com/putikeeg-cw-pu2tqf/install/) · [Wiki](https://firmware.moretes.com/putikeeg-cw-pu2tqf/wiki/)

![O treinador com o indicativo na tela](docs/social.png)

Firmware novo para o PuTiKeeg CW Trainer (placa `CW_MINI_V2.0D`) que ensina código Morse do zero até o primeiro
contato, em português e inglês. Ele também roda [no navegador](https://firmware.moretes.com/putikeeg-cw-pu2tqf/trainer/), então dá para experimentar antes de abrir
qualquer coisa.

<p><img src="docs/screens/pt/home_continue.png" width="24%" alt="Tela inicial"> <img src="docs/screens/pt/listen_grid.png" width="24%" alt="Exercício de ouvir"> <img src="docs/screens/pt/qso_01.png" width="24%" alt="Contato simulado"> <img src="docs/screens/pt/game_world.png" width="24%" alt="Jogo volta ao mundo"></p>

> [!NOTE]
> **Projeto concluído, versão 1.0.0.** Gravado e testado num aparelho de verdade em 24/12/2026: tela, som, chave reta e
> chave dupla.

> [!WARNING]
> **O firmware original não pode ser recuperado.** O chip não deixa ler o que está gravado, então não existe backup.
> Só grave se aceitar isso.

## O que ele faz

- **Um curso de verdade.** 20 aulas, 44 caracteres. Conheça o som, reconheça, transmita e depois leia palavras. As
  letras tocam a 20 PPM com pausas longas, para você aprender o som e não os pontinhos.
- **A vida no ar.** 44 abreviações, 20 códigos Q, alfabeto fonético, prefixos de 18 países e cortesias. Seis contatos
  simulados: responder a um CQ, chamar CQ, POTA, contest, pileup de DX e bate-papo.
- **Jogos.** Três vidas, 60 segundos, volta ao mundo e velocidade. XP, 10 patentes e 18 medalhas.
- **A sua chave.** Reta ou dupla, descoberta com um ponto e um traço. Iambic A e B.
- **O seu indicativo.** Abre a tela e entra nos exercícios e nos contatos.

## Instalar

O [instalador do site](https://firmware.moretes.com/putikeeg-cw-pu2tqf/install/) coloca seu indicativo, nome, cidade, rádio e antena e grava tudo pelo Chrome ou
Edge. Você precisa de um adaptador USB-serial e de soldar um diodo Schottky e um resistor de 100 Ω em dois lugares vazios
da placa, porque a porta USB-C do treinador só carrega a bateria. [Ligação e passo a passo](docs/pt/install.md).

Sem adaptador, [uma placa ESP32 comum resolve](docs/pt/esp32.md). Foi assim que gravamos o primeiro aparelho.

## Personalizar

Preencha o formulário do site, sem compilar nada, ou edite
[`identity.c`](firmware/src/app/identity.c). As aulas e os contatos ficam em
[`content.c`](firmware/src/app/content.c). [Guia](docs/pt/customize.md).

## Compilar

```sh
./firmware/build.sh   # CMake e SDCC 4.6
./firmware/test.sh    # testes no computador
./site/build.sh       # site, com Emscripten e markdown do Python
```

[Como o código se divide e o que os testes conferem](docs/pt/build.md). Achou um problema ou testou no seu aparelho? Abra uma
[issue](https://github.com/fernandofatech/putikeeg-cw-pu2tqf/issues).

## Créditos e licença

Este é um fork do [putikeeg_cw_trainer](https://github.com/Quard/putikeeg_cw_trainer), de Vadym Zakovinko, UT2UBM. Vêm
de lá a engenharia reversa da placa, os drivers de tela, som, botões e EEPROM, o teclador e o tocador. O curso, as
telas, os jogos, os contatos, o simulador, o instalador e o site são novos.

Código: [BSD-3-Clause](LICENSE). Hardware: [CERN-OHL-P-2.0](hardware/LICENSE). Fonte e protocolo de gravação:
[avisos de terceiros](THIRD_PARTY_NOTICES.md). Projeto independente, sem ligação com a PuTiKeeg.
