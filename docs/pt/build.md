# Compilar e contribuir

## Ferramentas

CMake 3.20 ou mais novo, SDCC 4.6 e um compilador C. Para o site, também Python, Node e Emscripten.

```sh
./firmware/build.sh        # gera firmware/build/putikeeg_cw_trainer.ihx
./firmware/test.sh         # testes no computador
pip install markdown
./site/build.sh            # gera o site em site/_dist
python3 -m http.server -d site/_dist
```

## Como o código se divide

| Pasta | O que tem |
|---|---|
| `firmware/src/app/` | Telas, curso, exercícios, jogos e progresso (deste projeto) |
| `firmware/src/{lcd,gfx,cw,sidetone,buttons,eeprom,...}` | Drivers e teclador, do projeto do UT2UBM |
| `firmware/Tests/` | Testes, com modelos dos pinos e da EEPROM |
| `site/sim/` | O firmware compilado para WebAssembly |
| `site/assets/stc.js` | Gravador do STC8H para Web Serial |
| `references/`, `hardware/` | Pesquisa e esquema da placa, do projeto original |

## Limites do chip

STC8H3K64S2: 60 KB de programa, 3 KB de RAM externa e 256 bytes de RAM interna. O `build.sh` falha se passar do limite. `firmware/tools/check_stack.py` calcula a pior pilha possível.

## O que os testes garantem

- Toda aula só usa caracteres já ensinados, e todo texto cabe na tela nos dois idiomas.
- Uma queda de energia durante a gravação do progresso não perde o que já estava salvo.
- O firmware inteiro roda de ponta a ponta, com os tempos do som medidos.
- O gravador do navegador manda os mesmos bytes que o `stcgal`.

Em 24/12/2026 a versão 1.0.0 foi confirmada num aparelho: tela, som, chave reta e chave dupla. A duração da bateria ainda não foi medida. Se testar no seu, conte o resultado numa [issue](https://github.com/fernandofatech/putikeeg-cw-pu2tqf/issues).
