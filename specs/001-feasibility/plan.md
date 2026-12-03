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

Usar a listagem ISO do 7-Zip e ler apenas os membros de identificação e o executável principal. O inventário reproduzível deve gravar o resultado em `local/` e propagar erros de leitura. Se faltar um ELF PPU analisável, interromper a seleção de funções reais.

Avaliar ps3recomp em checkout separado dentro de `local/`. Preferir o teste de conformidade PPU fornecido nessa revisão. Exigir execução do binário gerado e conferir o total de casos; geração isolada ou teste pulado não satisfaz esse aceite.

Padronizar em inglês as strings da ferramenta de inventário para F008. Preservar as responsabilidades de leitura, parsing, hash e gravação já separadas em funções. Validar pelo ponto de entrada da CLI e por entradas inválidas.

Para o ambiente de F003, manter CPython Windows x64 independente, com versão, origem, licença e hash registrados. Usar `local/` para a distribuição e o cache externo do Poetry para a venv. Executar os ensaios com `poetry run python`.

Manter Poetry em ambiente de ferramenta separado sob `local/`, configurar `virtualenvs.in-project = false` e criar a venv dedicada fora do checkout. Declarar o projeto como ambiente de ferramentas com `package-mode = false`. As ferramentas atuais usam biblioteca padrão. Validar lock, instalação, inventário e ensaio PPU por Poetry.

A refatoração de legibilidade usa `struct.Struct` para nomear layouts e obter seus tamanhos. Separar cálculos de limites das decisões que os validam. Tornar os caminhos de extração e gravação explícitos e reaproveitar o mapeamento de membros extraídos. Testes de regressão devem cobrir limites válidos e inválidos e o relatório completo da mídia.

Após receber o ELF utilizável, executar `ppu_loader.py`, `prx_analyzer.py` e `extract_spu_images.py` da revisão fixa. Guardar relatórios, hashes e extrações em `local/analysis-blus30285/`. Nomes resolvidos pelo banco de NIDs indicam identificação de imports. Cobertura funcional depende de testes por serviço.

Para a função pequena, reutilizar `PPULifter.lift_function` e os helpers emitidos pelo candidato. O driver local usa `ppu_context.h`, conforme o ensaio de conformidade já executado. Compilar com MSVC x64 no ambiente existente. O driver e os resultados ficam locais, com comandos e limites descritos na validação.

Versionar o script original de reprodução em `tools/verify_ppu_leaf.py`. Ele lê a seleção local, verifica o padrão de instruções e a revisão auditada, gera os casos, compila e executa o ensaio. O código emitido do jogo, driver, seleção, executável e resultados permanecem em `local/analysis-blus30285/`.

Para F009, consultar Best-README-Template, UnleashedRecomp e Zelda64Recomp. Adaptar apresentação, índice, requisitos, uso, roadmap e créditos ao estado deste projeto. Centralizar evidências detalhadas na validação existente e orientar a instalação pelo guia de ambiente. Verificar o README e corrigir a descrição inicial desatualizada do roadmap vinculado.

Para a legibilidade de `verify_ppu_leaf.py`, manter a representação de seleção e os helpers do candidato. Reutilizar layouts `struct.Struct` nomeados para instruções, imediato e cabeçalho PE. Extrair as etapas de compilação, leitura x64 e execução hoje concentradas em `main`. Comparar o corpus com a implementação anterior e conferir resultados e rejeições com entradas sintéticas, além da execução real.

Antes de remover a venv local, validar o ambiente externo com os 18 testes, inventário e ensaio nativo de 1.039 casos. Conferir que o alvo da remoção é exatamente a pasta `.venv` deste checkout. Registrar a decisão de linguagem e atualizar as instruções correntes, preservando as evidências históricas.

Para T009, obter LLVM 22.1.8 do release oficial e conferir o hash registrado pela CI da revisão fixa do candidato. Extrair a ferramenta sob `local/toolchains/`, reutilizar MSVC/Windows SDK e CMake/Ninja já localizados. Configurar e compilar o runtime com testes nativos selecionados. Manter código externo e saídas em `local/`.

Versionar a automação original em `tools/verify_runtime.py`, com caminhos explícitos para CMake/Ninja, verificação da revisão e do compilador e logs locais. Reproduzir o build Release e exatamente os 11 testes nativos selecionados, conferindo nomes e resultados no relatório JUnit do CTest. O comando deve falhar se qualquer etapa ou teste falhar. Não executar testes de interpretação SPU nem o jogo nesse ensaio.

Em paralelo lógico à compilação, usar as ferramentas de análise existentes para percorrer a entrada PPU e a tabela de imports. Registrar o grafo inicial, a relação NID/handler e a avaliação das 13 imagens SPU de conteúdo distinto. Usar Python somente para automatizar essas ferramentas e consolidar evidências. Decidir o menor experimento de boot a partir das lacunas observadas.
