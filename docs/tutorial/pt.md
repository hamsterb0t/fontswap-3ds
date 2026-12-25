# FontSwap para Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · **Português** · [Nederlands](nl.md) · [Русский](ru.md)

Uma 3DS só conhece bem as letras da sua região. Um jogo coreano numa consola americana, por exemplo, pode mostrar quadrados vazios em vez do texto. O FontSwap põe o tipo de letra certo quando inicias um jogo e volta a pôr o da consola quando sais.

- Funciona sozinho em todos os jogos
- Lê a região de cada jogo, por isso não há nada para configurar
- Só muda o tipo de letra na memória de trabalho. Nada é escrito na memória interna (NAND) e ao reiniciar tudo volta ao normal
- Os ficheiros de tipo de letra são criados na tua própria consola com os tipos de letra que já lá estão

## 1. O que é preciso

- Uma consola com **Luma3DS 13 ou mais recente** (custom firmware). Se ainda não o tens, segue primeiro [3ds.hacks.guide](https://3ds.hacks.guide/)
- Cerca de 20 MB livres no cartão SD

## 2. Copia os ficheiros

1. Transfere `fontswap-3ds-v1.3.zip` da página Releases e extrai os ficheiros.
2. Desliga a consola e põe o cartão SD no PC.
3. Se já existir `luma/plugins/default.3gx` no cartão SD, muda-lhe primeiro o nome. Só se pode usar um plugin deste tipo de cada vez.
4. Copia as pastas `luma` e `3ds` do zip para a raiz do cartão SD. Se te for perguntado, junta as pastas.
5. Volta a pôr o cartão SD na consola. **Mantém SELECT premido** enquanto ligas a consola.
6. No menu do Luma3DS, ativa **Enable game patching** e prime START para guardar.

## 3. Liga o Plugin Loader

1. Prime ao mesmo tempo **L + Baixo no botão direcional + SELECT**. Abre-se o menu Rosalina.
2. Põe **Plugin Loader** em **[Enabled]**.
3. Escolhe **Save settings**, se a tua versão do Luma3DS tiver essa opção, para ficar ligado depois de reiniciar.
4. Prime B para sair do menu.

## 4. Cria os ficheiros de tipo de letra (uma só vez)

Os tipos de letra são da Nintendo, por isso não estão na transferência. A aplicação cria os ficheiros com os tipos de letra da tua consola. Não é preciso um PC.

1. Abre o Homebrew Launcher e inicia o **FontSwap**.
2. O FontSwap cria sozinho os ficheiros de tipo de letra. Espera até aparecer **Ficheiros de tipo de letra criados**. Não desligues a consola. Se faltar um tipo de letra na consola, a aplicação pergunta se o queres instalar: toca em **Instalar**.
3. Se aparecer o botão **Criar ficheiros de região**, toca nele também. Os jogos de outras regiões precisam destes pequenos ficheiros para arrancar bem.
4. Quando o ecrã superior mostrar **Tudo pronto. Não é preciso mais nada.**, prime START para sair.

![Criar ficheiros de tipo de letra](../images/make-pt.png) ![Tudo pronto. Não é preciso mais nada.](../images/ready-pt.png)

## 5. Joga

Inicia um jogo. É só isso. Depois de instalares novos jogos de outras regiões, abre o FontSwap outra vez e toca em **Criar ficheiros de região** se aparecer.

- **Automático (recomendado)**: cada jogo recebe as letras da sua região
- **Tipo de letra unificado (sempre o mesmo)**: um único tipo de letra para coreano e japonês, usado sempre. Podem faltar caracteres japoneses raros. Ainda não foi testado numa consola real e só serve para consolas japonesas, americanas e europeias

## 6. Desligar ou remover

Põe o Plugin Loader em [Disabled] no menu Rosalina, ou apaga `luma/plugins/default.3gx`, e reinicia a consola. Também podes apagar a pasta `3ds/fontswap`.

## 7. Se algo correr mal

**O texto do jogo continua a faltar**  
Verifica se o Plugin Loader está em [Enabled] e se o FontSwap mostra "Tudo pronto. Não é preciso mais nada.".

**Um jogo bloqueia ao arrancar**  
Abre o FontSwap e toca em Criar ficheiros de região. Se continuar a bloquear, põe o Plugin Loader em [Disabled] enquanto jogares esse jogo. Verifica também se Enable game patching está ativado (mantém SELECT premido ao ligar a consola).

**Aparece "Outdated plugin loader"**  
Atualiza o Luma3DS para a versão mais recente.

**Não é possível criar os ficheiros de tipo de letra**  
Verifica se o cartão SD tem espaço livre suficiente e não está protegido contra escrita, e tenta outra vez. Se faltar na consola um tipo de letra necessário, a aplicação pergunta primeiro e depois instala o original a partir do servidor de atualizações da Nintendo (requer Wi-Fi). É a única vez que escreve na memória da consola. Um tipo de letra já existente só é substituído se o escolheres: se o tipo de letra coreano da consola não for o original (por exemplo, um tipo de letra coreano e japonês combinado), a aplicação pergunta se queres **restaurar o tipo de letra original** ou **manter o tipo de letra atual** e criar os ficheiros com ele. Depois de restaurar, reinicia a consola.

**Alguns menus mostram letras erradas**  
Reinicia a consola. O tipo de letra original é carregado de novo.

## 8. Consolas testadas

Os testes em consolas reais foram feitos apenas com:

| Consola | Versão do sistema | Luma3DS | O que foi testado |
|---|---|---|---|
| New 3DS (EUA) | 11.17.0-50U | 13.3.3 | Jogos coreanos e americanos em modo automático. |
| 3DS de modelo antigo (Coreia) | 11.16.0-42K | 13.5 | Criar os ficheiros de tipo de letra com o botão da aplicação (só nesta consola). Não foram testados jogos nela |
| New 3DS XL (Europa) | 11.17.0-50E | 13.5 | o botão Criar ficheiros de tipo de letra funciona (relato de um utilizador) |

As duas primeiras linhas foram testadas com a versão 1.0. A versão 1.1 mudou a forma como os ficheiros de tipo de letra são criados e o que o ecrã mostra quando algo falha; isto só foi experimentado num emulador. A reparação automática adicionada na versão 1.2 só foi testada num PC, não numa consola.

**Mais nada foi testado numa consola real.** Outras regiões, modelos e versões foram, no máximo, experimentados num emulador ou por simulação. Faz primeiro uma cópia de segurança do cartão SD e, por favor, abre uma issue para nos contares como correu.
