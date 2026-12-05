# Plano até o protótipo jogável

Incremento ativo em [002 — protótipo jogável](../specs/002-playable-prototype/spec.md). Investigação anterior preservada em [001](../specs/001-feasibility/validation.md).

## Objetivo e progresso

Uma luta original de exibição offline contra a CPU, com um par de boxeadores, uma arena, controle Xbox/XInput, áudio, resultado e retorno ao menu. Aceite final em três execuções completas no Windows x64, sem interpretação/JIT de CPU convidada.

**Progresso verificado de 20%.** Foram concluídos quatro dos 20 critérios, com cinco pontos percentuais cada. Esse índice acompanha entregas verificadas, sem estimar tempo restante ou probabilidade de sucesso. Código gerado, contagem de imports e quantidade de commits não representam critérios concluídos.

| Etapa | Peso | Acumulado ao concluir | Entrega | Estado |
| --- | --- | --- | --- | --- |
| E0 — base | 10% | 10% | Identidade/licenças e ferramentas/ensaios verificados | Concluída, P01/P02 |
| E1 — pipeline | 5% | 15% | Preparação local e executável integrado reproduzíveis | Concluída, P03 |
| E2 — PPU | 15% | 30% | Memória/ABI, serviços e inicialização real instrumentada | P04 concluída; P05/P06 abertas |
| E3 — SPU | 20% | 50% | Tradução, registro, DMA/SPURS e execução antecipada | Pendente, P07–P10 |
| E4 — apresentação | 15% | 65% | Primeiro frame, recursos gráficos e menu original | Pendente, P11–P13 |
| E5 — entrada/áudio | 10% | 75% | Controle XInput e áudio WASAPI verificados | Pendente, P14/P15 |
| E6 — luta | 15% | 90% | Carregamento, rounds contra CPU e resultado/retorno | Pendente, P16–P18 |
| E7 — validação | 10% | 100% | Desempenho, três ciclos e reconstrução documentada | Pendente, P19/P20 |

Os critérios e dependências estão nas [tarefas](../specs/002-playable-prototype/tasks.md). O estado muda somente com evidência na [validação](../specs/002-playable-prototype/validation.md). Evidência invalidada reabre o critério e revisa o percentual explicitamente.

## Execução

O [plano de implementação do incremento 002](../specs/002-playable-prototype/plan.md) é a fila do orquestrador. Trabalhar continuamente na próxima dependência necessária, sem pedir confirmação a cada etapa. Bloqueios técnicos levam a diagnóstico, correção e nova validação. Perguntar apenas por material indispensável, decisão do usuário ou mudança do objetivo. Registrar progresso, evidência e próxima ação no [estado do projeto](../PS3_PROJECT_STATE.md) para retomar sem reconstruir o contexto do chat.

SDD proporcional e alterações revisáveis no checkout. Código e exceções em inglês, C/C++ nos componentes do port e Python/Poetry nas automações necessárias. Código e dados derivados do jogo ficam em `local/`, fora do Git.

Usar o PC atual como referência inicial, Ryzen 7 9800X3D e RTX 5070. Determinar resolução e cadência originais durante a integração. Preservar fidelidade e medir antes de otimizar. Carreira, online, outros pares/arenas e requisitos para outros PCs ficam fora deste protótipo.

## Marcos do DevKit e do port

O M0 prepara a equipe e as ferramentas. Os marcos abaixo situam essa infraestrutura em relação aos critérios existentes do jogo. A ordem de implementação acompanha as dependências observadas no trace.

| Marco | Entrega e critério correspondente | Situação |
| --- | --- | --- |
| M0 — DevKit | Descoberta de perfis/skills, delegação, retomada, análise MCP e SDD | [Concluído com evidências](../specs/003-devkit-foundation/validation.md) |
| M1 — ambiente | Build Windows x64, Poetry, toolchain e diagnóstico | Ambiente e ensaios básicos verificados em P02/P03 |
| M2 — análise | Mídia, versão, ELF e inventário local | Identidade em P01 e análise inicial registradas |
| M3 — recompilação estática | PPU, tradução e registro SPU | P04 aceito, P07–P10 abertos |
| M4 — boot nativo | Executar até a entrega aos subsistemas | P06 aberto, prefixo instrumentado |
| M5 — serviços | Memória, módulos, threads e arquivos usados pelo jogo | P05 aberto, dependência imediata de M4 |
| M6 — gráficos | Frame real e recursos da RSX | P11/P12 abertos |
| M7 — menus | Carregamento e navegação na interface original | P13 aberto, navegação depende de P14 |
| M8 — áudio e entrada | XInput e WASAPI com cadência verificada | P14/P15 abertos; teclado fora do aceite deste protótipo |
| M9 — primeira luta | Arena, rounds, resultado e retorno ao menu | P16–P18 abertos |
| M10 — estabilidade | Três lutas, reconstrução e medições | P19/P20 abertos |

## Próxima entrega

P05 continua aberta. Os dois presets já retornaram do syscall de criação de semáforo e confirmaram a fronteira de 256 intervalos na série principal. O [ensaio OPD de 481 intervalos](../specs/002-playable-prototype/validation.md#tabela-de-inicializadores-ppu) ultrapassou essa parada. A próxima ação é acrescentar, no ensaio isolado, a chamada interna observada no 73º inicializador e validar o novo trace. Em paralelo, P07 pode investigar as 20 palavras ainda não classificadas da imagem SPU restante. Boot completo, menu e luta permanecem pendentes; o progresso segue em 20%.
