# NO RUBBERBANDING

**As corridas do GTA VI são armadas. Este mod deixa elas justas.**

Quando você lidera, o jogo dá motor e aderência a mais para quem está atrás, até te alcançarem. Quando você fica para trás, os líderes freiam e esperam. O NO RUBBERBANDING desliga isso, ou reduz até o ponto que você quiser, em uma página própria no menu de pausa.

**[Baixar a versão mais recente](https://github.com/H0TL1N3-hub/no-rubberbanding/releases)** · [Ver o vídeo](https://www.youtube.com/watch?v=2G0L637q3Aw) · [Página no gta6-mods.fr](https://gta6-mods.fr/pt/no-rubberbanding/) · [Read it in English](README.md) · [Histórico de versões (em inglês)](CHANGELOG.md)

Por **Hotline**. Um plugin do [VISE](https://github.com/letilav0/VISE). Código aberto, licença MIT.

## O que faz

- **Rivais sem força extra.** Ninguém mais ganha velocidade do nada.
- **Os líderes correm de verdade.** Eles quase não freiam para te esperar.
- **Um limite de velocidade para cada rival,** na velocidade máxima do próprio carro.
- **Sem rival disparado.** Quem abre mais de 150 m dos outros rivais é segurado, para dar para alcançar.

O seu carro nunca é alterado, nada acontece fora das corridas e nenhum arquivo do jogo é tocado.

## Requisitos

- GTA VI para PC, versão **1.0.2.1**
- **VISE 0.9.8** (versão testada)
- Só para um jogador, offline

## Instalação

1. Instale o [VISE](https://github.com/letilav0/VISE) e abra o jogo uma vez, para ter certeza de que ele funciona.
2. Baixe `NoRubberbanding-1.0.3.zip` em [Releases](https://github.com/H0TL1N3-hub/no-rubberbanding/releases) e extraia.
3. Copie `NoRubberbanding.asi` e `NoRubberbanding.ini` para a pasta `plugins`, ao lado do programa que você usa para rodar o jogo.
4. Abra o jogo e entre em **Start > MODS**.

## Ajustes

Tudo o que você precisa está em **Start > MODS**. A mudança é salva na hora e passa a valer quando você sai da pausa.

**Page Down** abre a mesma página a qualquer momento, na pausa ou jogando, mesmo que MODS não apareça no menu Start. Aperte de novo, ou Esc, para fechar. Se você abrir jogando, o jogo continua rodando atrás da página, então pare o carro antes.

| Ajuste | Padrão | O que muda |
|---|---|---|
| **Limite de velocidade dos rivais** | Ligado | Segura cada rival na velocidade máxima estimada do próprio carro, nunca abaixo de 144 km/h |
| **Força extra dos rivais (%)** | 0 | Motor e aderência que o jogo dá aos rivais além do que o carro deles tem. 0 = nenhuma, 100 = jogo original |
| **Esperar por você (%)** | 10 | Quanto freia quem está muito à sua frente. 0 = ninguém espera, 100 = jogo original |

| | Escolher | Mudar | Restaurar o padrão | Voltar |
|---|---|---|---|---|
| **Controle** | Cima / Baixo | Esquerda / Direita | X | B |
| **Teclado** | Cima / Baixo | Esquerda / Direita | X | Esc ou Page Down |

Com mais de um mod na página, LB / RB ou Q / E trocam de aba.

<details>
<summary><b>Avançado: o arquivo de ajustes</b></summary>

O `NoRubberbanding.ini` guarda os mesmos ajustes e mais alguns. Ele é lido quando o jogo abre.

| Chave | Padrão | Significado |
|---|---|---|
| `[race] speed_cap` | `1` | Limite de velocidade: 1 = ligado, 0 = desligado |
| `[race] extra_power` | `0` | Força extra dos rivais, de 0 a 100 |
| `[race] wait_for_you` | `10` | Esperar por você, de 0 a 100 |
| `[race] lone_leader` | `1` | Se um rival disparar muito à frente dos outros rivais, ele é segurado até o fim da corrida, para dar para alcançar: 1 = ligado, 0 = desligado |
| `[race] min_cap` | `40` | O limite nunca fica abaixo disto, em metros por segundo (de 10 a 150) |
| `[race] cap_margin` | `100` | Limite em % da velocidade máxima do próprio carro (de 50 a 200) |
| `[page] start_row` | `1` | Mostra o mod no menu Start: 1 = ligado, 0 = desligado |
| `[page] open_key` | `PageDown` | Tecla que abre a página. 0 = nenhuma. Ou PageUp, Home, End, Insert, Delete, Pause, ScrollLock, F1 a F12 |
| `[page] menu_label` | vazio | Nome no menu Start. Vazio = MODS |
| `[log] race_log` | `0` | 1 = grava a posição de cada carro, uma vez por segundo, em `NoRubberbanding-races.csv` |

</details>

## Limitações conhecidas

- **Um rival ainda pode abrir vantagem por um tempo.** Em algumas corridas um rival é muito mais rápido nas curvas, sem força extra do elástico, e ainda não sei o motivo. O [vídeo de exemplo](https://www.youtube.com/watch?v=2G0L637q3Aw), gravado antes da versão 1.0.3, mostra uma dessas corridas. Agora, quando um rival fica mais de 150 m à frente dos outros rivais por 10 segundos, o mod o segura até o fim da corrida, para dar para alcançar. Dois rivais que disparam juntos não são segurados. Para esses, minha sugestão oficial continua sendo jogar pra fora da pista logo no começo, hahaha.
- **Com carros rápidos, o limite de velocidade pode não fazer diferença.** Eles raramente chegam à velocidade máxima estimada. O limite pesa mais em corridas com carros mais lentos.
- **Um líder que você não consegue alcançar não vai te esperar.** Se ficar difícil demais, aumente *Esperar por você*.

## Compatibilidade

| | |
|---|---|
| **Versão do jogo** | Feito para a 1.0.2.1. Em qualquer outra, o plugin não mexe nas corridas |
| **Carregador de mods** | Testado com o VISE 0.9.8. Outros carregadores não são suportados |
| **Corridas** | Confirmado em corridas de circuito com 16 carros. As corridas de rua ainda não foram testadas; relatos são bem-vindos |
| **Fair Races** | Não precisa dos dois. Se os dois estiverem instalados, este mod deixa o limite de velocidade com o Fair Races |
| **Outros mods de corrida** | Se outro mod alterar a mesma função das corridas, fica com ela o que carregar primeiro, e a página avisa quando um ajuste não tem efeito |

## Idiomas

A página sempre usa o idioma do jogo. Ela fala todos os 13: English, Português (Brasil), Español (España), Español (Latinoamérica), Français, Italiano, Deutsch, Polski, Русский, 日本語, 한국어, 简体中文 e 繁體中文. Qualquer outro aparece em inglês. Correções de quem fala esses idiomas são muito bem-vindas.

Russo, japonês, coreano e chinês usam as fontes do Windows. Podem ficar diferentes, ou faltar, se essas fontes não estiverem instaladas.

<details>
<summary><b>Ver a página nos 13 idiomas</b></summary>

![A página de ajustes nos 13 idiomas do jogo](docs/languages.png)

</details>

## Desinstalação

Apague `NoRubberbanding.asi` e `NoRubberbanding.ini` da pasta `plugins`, e também `NoRubberbanding.log` e `NoRubberbanding-races.csv`, se existirem. Nada fica no jogo nem no seu save.

## Ajuda

Se **MODS** não aparecer no menu Start, aperte **Page Down**. Se a página também não abrir assim, abra `plugins\NoRubberbanding.log`: ele diz o que aconteceu. Continua com problema? [Abra uma issue](https://github.com/H0TL1N3-hub/no-rubberbanding/issues) e anexe esse arquivo. Pode escrever em português.

---

# Para desenvolvedores

## Como funciona

**Elástico (rubberbanding).** A cada quadro da corrida o jogo compara cada rival com você, usando uma tabela com uma linha por carro: força extra para quem está atrás, menos força e um limite de velocidade mais baixo para quem está na frente, e vantagens fixas para alguns pilotos. O plugin ajusta esses números logo antes de a função do jogo rodar e os devolve em seguida, então nada fica alterado na tabela.

**Limite de velocidade.** O plugin anota os carros que o script da corrida prepara, pergunta ao jogo a velocidade máxima estimada de cada um e a define como máxima. Também segura as mudanças de potência e de velocidade que os scripts da corrida fazem nesses carros. No fim da corrida, os carros são soltos.

**Segurança.** Antes de mexer em uma função, o plugin confere a versão do jogo e os primeiros 32 bytes dela. Se algo for diferente, ele não mexe nela.

## Como compilar

É preciso Windows e o Visual Studio 2022, ou o Build Tools gratuito, com as ferramentas de C++.

```bat
build.bat
```

Isso gera o `NoRubberbanding.asi` e roda os testes. `build.bat mod` gera só o plugin.

## Testes

Os testes carregam o plugin de verdade com um VISE e um jogo falsos, então não é preciso ter o jogo. Eles cobrem a lógica da corrida, o arquivo de ajustes, a convivência com outros mods, os idiomas e a página de ajustes. Eles não substituem uma corrida real: teste a sua mudança também no jogo.

## Estrutura

| Caminho | Conteúdo |
|---|---|
| `src/race.h` | A corrida: elástico, limite de velocidade e reforços dos scripts |
| `src/shared_menu.h` | A página no menu de pausa, compartilhada com outros mods ([como usar, em inglês](docs/shared-menu.md)) |
| `src/shared_menu.rc`, `src/shared_menu_*.ttf` | As fontes dessa página, geradas por `tools/make_fonts.py` |
| `src/page.h` | Os ajustes que este mod mostra nessa página |
| `src/languages.h` | Os textos deste mod, um bloco por idioma |
| `src/game_addresses.h` | Tudo o que depende da versão do jogo |
| `src/core.h` | Registro, arquivo de ajustes e chamadas nativas |
| `src/plugin.cpp`, `src/plugin.rc` | Inicialização e informações de versão |
| `sdk/vise.h` | O cabeçalho de plugins do VISE 0.9.8, sem alterações |
| `test/` | Testes |

Para outra versão do jogo, comece por `src/game_addresses.h`. Antes de enviar uma mudança, veja o [CONTRIBUTING.md](CONTRIBUTING.md) (em inglês).

## Licença

[MIT](LICENSE). Edite, traduza, adapte ou faça o seu mod a partir dele, gratuito ou pago. A licença pede que você mantenha o aviso de direitos autorais. Por favor, dê também os créditos a **Hotline** na página do seu mod, e a Glenn McClelland (Fair Races) se usar a parte do limite de velocidade.

## Créditos

- **Hotline**: autor do NO RUBBERBANDING.
- **Glenn McClelland**: autor do **Fair Races**. A ideia e o comportamento do limite de velocidade, e de segurar os reforços dos scripts, vêm do Fair Races. O código daqui foi escrito a partir da documentação pública dele.
- **letilav0** e colaboradores: [VISE](https://github.com/letilav0/VISE) e o SDK dele.

Os avisos de terceiros estão em [THIRD_PARTY.md](THIRD_PARTY.md).

Este é um mod feito por fã, sem ligação com a Rockstar Games nem com a Take-Two Interactive. Nenhum arquivo do jogo é distribuído aqui.
