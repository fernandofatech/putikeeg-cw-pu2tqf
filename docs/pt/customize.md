# Personalizar

## Sem compilar

O [instalador do site](https://fernandofatech.github.io/putikeeg-cw-pu2tqf/install/) troca estes dados antes de gravar:

| Campo | Tamanho | Onde aparece |
|---|---|---|
| Indicativo | 10 | Abertura, menu, exercícios e QSOs |
| Nome | 8 | QSOs |
| Estado | 4 | POTA e frases |
| QTH | 16 | QSOs |
| Zona CQ | 2 | Contest |
| Rádio e antena | 8 e 10 | Bate-papo |
| Idioma | | Primeira vez que liga |

Letras sem acento, números e `/ . , ? -`. O botão **Baixar o arquivo com meus dados** gera um `.ihx` pronto para o `stcgal`.

## No código

Edite `firmware/src/app/identity.c` e compile. É um arquivo curto, com um campo por linha.

Outras mudanças fáceis:

- **Aulas, abreviações e QSOs**: `firmware/src/app/content.c`. Os sinais `$ # % & @ ^ ~ !` viram indicativo, estação DX, nome, estado, QTH, zona, rádio e antena.
- **Textos das telas**: `firmware/src/app/text_table.h`, com inglês e português lado a lado.
- **Ícones**: `firmware/tools/make_icons.py`.

O curso do site lê esses mesmos arquivos. Os testes avisam se um texto não couber na tela ou se uma aula usar letra que ainda não ensinou.

## Outro idioma

A fonte cobre o alfabeto latino, com os acentos do português desenhados por cima. Para um terceiro idioma, acrescente uma coluna em `text_table.h` e em `content.c`. Restam menos de 3 KB livres no chip, então talvez seja preciso trocar um idioma em vez de somar.
