# Como funciona o FontSwap

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · **Português** · [Nederlands](nl.md) · [Русский](ru.md)

Esta página explica o que o FontSwap faz dentro da consola. Não precisas dela para usar a aplicação. Para isso, vê o [guia](../tutorial/pt.md).

## 1. O problema

Uma 3DS tem um **tipo de letra partilhado**. Quando a consola arranca, um módulo do sistema (NS) descomprime o tipo de letra da região da consola, da memória da consola (NAND) para um bloco fixo da RAM. O Menu HOME e quase todos os jogos desenham o seu texto com esta única cópia.

Há quatro tipos de letra destes:

| Nome curto | Região | Letras principais |
|---|---|---|
| `std` | Japão, EUA, Europa, Austrália | latinas, kana, kanji japoneses |
| `kr` | Coreia | latinas, hangul |
| `cn` | China | latinas, chinês simplificado |
| `tw` | Taiwan | latinas, chinês tradicional |

Um jogo coreano numa consola americana pede hangul, o tipo de letra `std` não o tem e o jogo mostra quadrados.

O FontSwap põe o tipo de letra certo neste bloco da RAM mesmo antes de o jogo começar e volta a pôr o da própria consola para o Menu HOME. A NAND só é lida. Depois de reiniciar, o NS volta a encher o bloco, por isso não fica nada da alteração.

## 2. As partes

| Parte | Onde está | O que faz |
|---|---|---|
| Plugin | `luma/plugins/default.3gx` | é executado no início de cada jogo, escolhe e escreve o tipo de letra |
| Aplicação | `3ds/fontswap.3dsx` | cria os ficheiros de tipo de letra uma vez, cria os ficheiros de região e guarda as definições |
| Ficheiros de tipo de letra | `3ds/fontswap/fonts/` | criados na tua consola a partir dos seus próprios tipos de letra |

O plugin usa o carregador de plugins do [Luma3DS](https://github.com/LumaTeam/Luma3DS). O Luma3DS carrega `default.3gx` em cada jogo e executa-o **antes** da primeira instrução do jogo. Quando o plugin termina, o jogo começa e encontra o tipo de letra certo como se sempre lá tivesse estado.

## 3. Como é um ficheiro de tipo de letra

```
cabeçalho   altura de uma linha e onde estão as outras partes
folhas      imagens com todas as letras em células iguais, 16 tons de cinzento
CWDH        a largura da letra de cada célula
CMAP        que carácter está em que célula
```

Para desenhar "A", um programa procura em CMAP a célula do "A", em CWDH a sua largura, e copia a célula da folha. Na RAM, as partes estão ligadas por endereços, e o bloco tem espaço para 3 350 400 bytes de tipo de letra. Dois tipos de letra completos não cabem.

## 4. O que acontece quando um jogo começa

1. O plugin pergunta ao Luma3DS o ID de título do programa em que está a ser executado. Só continua se for um jogo ou uma demo.
2. Procura o bloco e verifica se ele contém mesmo um tipo de letra. Se algo parecer errado, não escreve nada.
3. Lê a região da consola no próprio bloco (um número indica qual dos quatro tipos de letra foi carregado no arranque). Não a pergunta ao sistema, porque o Luma3DS pode responder com a região do jogo (vê a secção 8).
4. Lê a região do jogo no ficheiro de ícone do próprio jogo, que tem uma lista de regiões permitidas.
5. Escolhe o tipo de letra. É usada a primeira regra que se aplicar:
   1. um tipo de letra que escolheste para este jogo
   2. um perfil que indique este jogo
   3. um tipo de letra que escolheste para a região do jogo
   4. um perfil para a região do jogo
   5. a região no ficheiro de região do jogo, `locale.txt`
   6. a região no ícone do jogo
   7. o tipo de letra da própria consola
6. Se esse tipo de letra já estiver no bloco, nada é escrito. Para o saber, o FontSwap deixa uma pequena marca (`FSWP` e o nome do tipo de letra) num sítio do bloco que não é usado.
7. Caso contrário, escreve o tipo de letra e o jogo começa.

Os jogos que funcionam em todas as regiões recebem o tipo de letra da própria consola. O que foi decidido é escrito em `3ds/fontswap/plugin.log`.

## 5. Um tipo de letra para dois programas

O Menu HOME continua a funcionar por trás do jogo e usa o mesmo bloco. Isto torna difícil uma simples troca de tipos de letra: o Menu HOME lembra-se do texto que já compôs como **posições de células**, não como caracteres. Se for posto outro tipo de letra, as mesmas células contêm outras letras e o Menu HOME mostra letras erradas.

Por isso, para jogos coreanos em consolas japonesas, americanas e europeias, a aplicação cria um tipo de letra especial, `dual_std_kr.bcfnt`:

- Começa como uma cópia exata do tipo de letra `std`. Cada letra que fica mantém a sua célula, por isso o texto que o Menu HOME já compôs continua certo.
- As letras coreanas vão para células vazias e para as células de kanji raros. A ordem é fixa: primeiro os kanji fora da lista-padrão japonesa dos kanji comuns (nível 1 de JIS), e os comuns só se isso não chegar. As letras kana, gregas e russas são partilhadas.
- Tem **duas listas** (CMAP) para as mesmas imagens. A lista HOME tem as letras de `std` e também o hangul. A lista do jogo tem as letras e as larguras do tipo de letra coreano, por isso o texto do jogo tem a largura que os seus autores previram.

```
                   ┌─ lista HOME ────→ letras de std + hangul
as mesmas células ─┤
                   └─ lista do jogo ─→ letras e larguras do tipo de letra coreano
```

Assim, passar do Menu HOME para o jogo e vice-versa significa mudar dois números no cabeçalho, e não escrever 3 MB. Se a seguir a um jogo coreano vier um americano ou europeu, o tipo de letra pode ficar, porque esses jogos não usam os kanji raros.

Para todos os outros pares, como um jogo chinês numa consola americana, o plugin escreve o tipo de letra completo da região do jogo, e volta a escrever o da própria consola quando o Menu HOME abre ou o jogo termina.

**Tipo de letra unificado** (uma definição) usa `uni_std_kr.bcfnt`. Este ficheiro tem as letras de `std` e o hangul com uma só lista e mantém mais kanji. É escrito uma vez depois de a consola arrancar e, a partir daí, nunca é alterado.

## 6. Escrever enquanto outros leem

O Menu HOME pode procurar uma letra a qualquer momento, mesmo a meio da escrita. Se seguisse um endereço escrito pela metade, bloquearia. Isto aconteceu mesmo numa New 3DS com uma versão inicial. Agora, o plugin trabalha por esta ordem:

1. Deixa no bloco a marca "não terminado". Se a consola for desligada ou o jogo for encerrado à força nesse momento, a execução seguinte sabe que tem de escrever outra vez.
2. Escreve as novas tabelas (CWDH e CMAP) num sítio que ninguém lê e completa os seus endereços.
3. Muda o cabeçalho para as novas tabelas de uma só vez.
4. Espera 60 ms, mais do que demora qualquer procura, antes de escrever por cima das tabelas antigas.
5. Escreve as imagens. No pior dos casos, uma letra fica errada por um momento, mas nada pode bloquear.
6. Muda a marca para o nome do tipo de letra.

Se a leitura do ficheiro de tipo de letra falhar a meio, é reposto o tipo de letra da própria consola.

**Como o plugin chega ao bloco.** Para os jogos, o bloco é só de leitura. O Luma3DS abre aos plugins uma janela para a memória física, e o bloco está sempre no início da parte do sistema dessa memória. O plugin escreve através desta janela. O espaço de endereços do jogo fica exatamente como estava, e isso é importante: com uma versão inicial que o alterava, um jogo parou logo no arranque.

## 7. De volta ao tipo de letra da consola

O Luma3DS avisa o plugin quando o Menu HOME abre, quando o jogo continua e quando termina. Uma pequena segunda thread espera por estes avisos e muda o tipo de letra de cada vez. O Luma3DS deduz os avisos a partir das chamadas do próprio jogo, por isso o aviso "o jogo continua" pode chegar um pouco cedo. Com o tipo de letra da secção 5, isto não faz mal. Com uma troca completa, o Menu HOME pode mostrar letras erradas por um momento.

## 8. Ficheiros de região

Alguns jogos perguntam à consola a sua região no início e param se não for a deles. O Luma3DS pode dar outra resposta a um jogo específico, se houver um ficheiro `luma/titles/<ID de título>/locale.txt` com, por exemplo, `KOR KO`. **Criar ficheiros de região** escreve este ficheiro para os jogos instalados de outra região. Usa a língua da tua consola, se os jogos dessa região a tiverem. Os ficheiros que já existem nunca são alterados. O Luma3DS só os lê se **Enable game patching** estiver ativado.

## 9. Porque é que os tipos de letra são criados na tua consola

Os tipos de letra são da Nintendo, por isso a transferência não contém nenhum. Mas uma consola também guarda na sua NAND tipos de letra de outras regiões, como dados normais do sistema que uma aplicação pode abrir. Se um tipo de letra não existir, é deixado de fora. **Criar ficheiros de tipo de letra** descomprime-os, cria os tipos de letra especiais e guarda tudo no cartão SD. Cada ficheiro só recebe o seu nome quando está completo, por isso nunca é usado um ficheiro escrito pela metade. Se faltar na consola um tipo de letra necessário, a aplicação pergunta primeiro e depois instala o original a partir do servidor de atualizações da Nintendo (requer Wi-Fi). É a única vez que escreve na memória da consola. Um tipo de letra já existente só é substituído se o escolheres: se o tipo de letra coreano da consola não for o original (por exemplo, um tipo de letra coreano e japonês combinado), a aplicação pergunta se queres **restaurar o tipo de letra original** ou **manter o tipo de letra atual** e criar os ficheiros com ele. Depois de restaurar, reinicia a consola.

O mesmo código existe para PC (`tools/inplace.py`). Os testes comparam os dois e, numa consola coreana, os ficheiros foram iguais, byte a byte.

## 10. Limites

- Só é trocado o tipo de letra partilhado. Um jogo que traz o seu próprio tipo de letra não precisa disto, e não há forma de ajudar um que espere letras que nenhum tipo de letra tem.
- O Luma3DS só executa um plugin em cada jogo. Se um jogo tiver o seu em `luma/plugins/<ID de título>/`, o FontSwap não é executado nele.
- Os emuladores não têm uma janela para a memória física. Neles, o plugin mapeia o bloco de outra forma, e os avisos sobre o Menu HOME não existem.
- O que foi testado numa consola real, e o que não foi, está no [README](../../README.md#what-has-been-tested).

## Onde encontrar isto no código-fonte

| Assunto | Ficheiro |
|---|---|
| início de um jogo, escrita, Menu HOME | `plugin/source/main.c` |
| escolha do tipo de letra | `src/fontrule.c`, `src/fontrule_ex.c` |
| criação dos tipos de letra | `app/source/fontmake.c`, o mesmo para PC em `tools/inplace.py` |
| ficheiros de região | `app/source/main.c` |
