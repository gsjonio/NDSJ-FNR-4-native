# Plano de investigação

## Sequência

1. Revisar o scaffold e confirmar a publicação do repositório.
2. Obter caminho local, identificar mídia e registrar metadados/hashes sem alterar originais.
3. Em paralelo lógico, avaliar documentação, código e licença de uma revisão fixa do candidato; executar teste sintético sem jogo.
4. Quando existir executável utilizável, inventariar PPU/SPU, PRX, imports e recursos observados.
5. Auditar lacunas por criticidade para o fluxo boot → menu → luta.
6. Projetar o experimento de uma função real pequena e decidir continuidade.

Este plano não solicita criação de subagentes; tarefas independentes podem ser feitas normalmente.

## Matriz a preencher com evidência

| Subsistema | Observado na cópia? | Evidência | Cobertura no commit avaliado | Lacuna / próximo experimento |
| --- | --- | --- | --- | --- |
| PPU / VMX / ABI | Desconhecido | Pendente | Pendente | Identificar ELF e funções |
| SPU / SPURS / DMA | Desconhecido | Pendente | Pendente | Localizar imagens e chamadas |
| RSX / shaders | Desconhecido | Pendente | Pendente | Identificar percurso de apresentação |
| Threads / memória / arquivos | Desconhecido | Pendente | Pendente | Inventariar imports |
| Áudio / controle | Desconhecido | Pendente | Pendente | Identificar APIs realmente usadas |

## Riscos que determinam o próximo passo

- Formato não utilizável: identificar pré-requisito, sem simular análise.
- Código ou dados carregados dinamicamente: descobrir regiões e cobrir tradução antecipada.
- SPU sem caminho estático: bloquear o marco nativo até solução verificável.
- Gráficos insuficientes: delimitar feature necessária; não iniciar um renderer genérico por suposição.
- Documentação contraditória: código/testes de revisão fixa são evidência mais forte.
- Licença incompatível com integração planejada: rever integração antes de copiar código.

## Ferramentas

Candidato: ps3recomp. Toolchain, versão de Python, compilador e comandos serão registrados após inspeção do commit.
Nenhum comando de build do jogo é prescrito enquanto não houver configuração validada.
