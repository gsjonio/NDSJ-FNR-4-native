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

Trabalhar continuamente na próxima dependência necessária, sem pedir confirmação a cada etapa. Bloqueios técnicos levam a diagnóstico, correção e nova validação. Perguntar apenas por material indispensável, decisão do usuário ou mudança do objetivo. Cada atualização informa percentual, entrega concluída, trabalho atual e bloqueio concreto.

SDD proporcional e microcommits revisáveis. Código e exceções em inglês, C/C++ nos componentes do port e Python/Poetry nas automações necessárias. Código e dados derivados do jogo ficam em `local/`, fora do Git.

Usar o PC atual como referência inicial, Ryzen 7 9800X3D e RTX 5070. Determinar resolução e cadência originais durante a integração. Preservar fidelidade e medir antes de otimizar. Carreira, online, outros pares/arenas e requisitos para outros PCs ficam fora deste protótipo.

## Próxima entrega

P05/P06, implementar carga de módulos com backend nativo para os serviços NETCTL necessários ao alvo offline. A parada atual é `cellSysmoduleLoadModule`, solicitando NETCTL; a tabela de flags do candidato não comprova disponibilidade das APIs. O prefixo já atravessa argumentos/TLS, aquisição/liberação de mutexes, consulta de identidade, consulta/alocação de memória, relógio e um par atômico. P07 continua com duas rejeições SPU, agora com o erro de montagem de segmentos delimitado. Boot completo, menu e luta permanecem pendentes; progresso de 20%.
