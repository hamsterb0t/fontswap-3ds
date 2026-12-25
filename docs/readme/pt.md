[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · **Português** · [Nederlands](nl.md) · [Русский](ru.md)

# FontSwap para Nintendo 3DS

Uma 3DS só conhece bem as letras da sua região. Os jogos de outras regiões podem mostrar quadrados vazios em vez do texto. O FontSwap dá sozinho a cada jogo um tipo de letra com as letras certas e depois volta a pôr o da consola.

**[Guia passo a passo](../tutorial/pt.md)**: instalação e utilização, com imagens.

| Primeira vez: toca em **Criar ficheiros de tipo de letra** | Depois: mais nada a fazer |
|---|---|
| ![First start](../images/make-pt.png) | ![Ready](../images/ready-pt.png) |

Texto coreano com o tipo de letra de uma consola dos EUA. É um pequeno programa de teste num emulador, não um jogo:

| Sem o FontSwap | Com o FontSwap |
|---|---|
| ![Without FontSwap](../images/without-fontswap.png) | ![With FontSwap](../images/with-fontswap.png) |

## O que faz

- Lê a região de cada jogo quando ele arranca e troca o tipo de letra partilhado na memória
- Nada para configurar em cada jogo. Se quiseres, há definições avançadas
- Os ficheiros de tipo de letra são criados **na tua consola**, com os tipos de letra que já lá estão. Não é preciso um PC
- Nada é escrito na memória interna (NAND). Ao reiniciar, tudo volta ao normal. Se faltar na consola um tipo de letra necessário, a aplicação pergunta primeiro e depois instala o original a partir do servidor de atualizações da Nintendo (requer Wi-Fi). É a única vez que escreve na memória da consola. Um tipo de letra já existente só é substituído se o escolheres: se o tipo de letra coreano da consola não for o original (por exemplo, um tipo de letra coreano e japonês combinado), a aplicação pergunta se queres **restaurar o tipo de letra original** ou **manter o tipo de letra atual** e criar os ficheiros com ele. Depois de restaurar, reinicia a consola.
- Aplicação em 12 línguas

## Instalação em resumo

1. Precisas de uma consola com [Luma3DS](https://github.com/LumaTeam/Luma3DS) 13 ou mais recente.
2. Transfere o zip em **Releases** e copia `luma` e `3ds` para a raiz do cartão SD.
3. Liga a consola mantendo SELECT premido, ativa **Enable game patching** e prime START.
4. Prime L + Baixo no botão direcional + SELECT, põe **Plugin Loader** em **[Enabled]** e escolhe **Save settings**.
5. Abre o **FontSwap** no Homebrew Launcher: cria sozinho os ficheiros de tipo de letra. Depois toca em **Criar ficheiros de região**, se aparecer.

Se já tiveres outro `luma/plugins/default.3gx`, muda-lhe primeiro o nome. Só se pode usar um.

## Consolas testadas

| Consola | Versão do sistema | Luma3DS | O que foi testado |
|---|---|---|---|
| New 3DS (EUA) | 11.17.0-50U | 13.3.3 | modo automático com jogos coreanos e americanos |
| 3DS de modelo antigo (Coreia) | 11.16.0-42K | 13.5 | o botão **Criar ficheiros de tipo de letra**. Os ficheiros eram iguais aos criados num PC. Não foram testados jogos nesta consola |
| New 3DS XL (Europa) | 11.17.0-50E | 13.5 | o botão **Criar ficheiros de tipo de letra** funciona (relato de um utilizador) |

As duas primeiras linhas foram testadas com a versão 1.0. A versão 1.1 mudou a forma como os ficheiros de tipo de letra são criados e o que o ecrã mostra quando algo falha; isto só foi experimentado num emulador. A reparação automática adicionada na versão 1.2 só foi testada num PC, não numa consola.

Os textos da aplicação foram revistos depois destes testes. Os novos textos só foram verificados num emulador.

**Mais nada foi testado numa consola real.** O botão **Criar ficheiros de tipo de letra** em consolas americanas, japonesas, chinesas e taiwanesas e a definição «Tipo de letra unificado» foram experimentados apenas num emulador. Os jogos em modelos antigos e em consolas de outras regiões foram experimentados apenas por simulação. Não foram experimentadas outras versões do sistema nem do Luma3DS.

Se experimentares noutra consola, abre uma issue para nos contares como correu.

## Sem ficheiros da Nintendo

Nem este repositório nem a transferência contêm tipos de letra. Não partilhes os ficheiros de tipo de letra criados na tua consola e não os anexes a issues.

## Como funciona

Como funciona o tipo de letra partilhado da 3DS, como o plugin o troca enquanto outros programas o leem e porque é que o Menu HOME mantém as suas letras.

**[Ler como funciona](../how-it-works/pt.md)**

## Para programadores

Vê [docs/BUILD.md](../BUILD.md) (em inglês).

| Pasta | Conteúdo |
|---|---|
| `plugin/` | o plugin que troca o tipo de letra quando um jogo arranca |
| `app/` | a aplicação FontSwap |
| `src/`, `include/` | as regras para escolher o tipo de letra (usadas por ambos) |
| `tools/` | a mesma criação de tipos de letra para PC, ferramentas para empacotar o plugin e a versão a publicar |
| `tests/` | testes que correm num PC |

## Licença

[MIT License](../../LICENSE). As bibliotecas têm as suas próprias licenças: [THIRD_PARTY.md](../../THIRD_PARTY.md).

Este é um projeto de fãs não oficial. Não é feito nem apoiado pela Nintendo. Nintendo 3DS é uma marca da Nintendo. Usa-o por tua conta e risco e guarda uma cópia de segurança.
