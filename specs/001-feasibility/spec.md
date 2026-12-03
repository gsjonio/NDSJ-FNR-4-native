# 001 — Viabilidade do port mínimo de PS3

Status: investigação local em andamento.

## Problema

Determinar se há um caminho verificável de uma cópia específica de Fight Night Round 4 PS3 para execução nativa mínima em Windows x64.

## Escopo

Identidade da cópia, pré-requisitos locais, avaliação de uma ferramenta candidata, inventário de dependências e plano do menor experimento real.

Não objetivos: implementar o jogo completo, oferecer launcher, prometer FPS, criar suporte genérico a PS3 ou trocar para Xbox 360.

## Requisitos e aceite

| ID | Requisito | Aceite observável |
| --- | --- | --- |
| F001 | Identificar a cópia | Title ID, região, atualização, formatos e SHA-256 registrados localmente; desconhecidos explícitos |
| F002 | Preservar material local | Originais intactos; staged tree sem dados ou derivados do jogo |
| F003 | Verificar ferramentas | Revisão e licença registradas; teste sintético reproduzível com saída real |
| F004 | Inventariar dependências | Imports e programas observados classificados por evidência e criticidade |
| F005 | Investigar execução nativa | Caminhos PPU/SPU avaliados para ausência de interpretação/JIT necessária ao MVP |
| F006 | Decidir o próximo passo | Matriz de lacunas e decisão prosseguir/condicionado/bloqueado com justificativa |
| F007 | Manter escopo pequeno | Experimento seguinte contribui para boot/menu/luta e não introduz recursos acessórios |
| F008 | Manter padrão de código em inglês | Identificadores, comentários, docstrings, mensagens, exceções e chaves de saída da ferramenta em inglês; aplicar DRY, SOLID e Clean Code |
| F009 | Apresentar o projeto no README | Abertura com objetivo e estado verificável, navegação, funcionamento, ambiente Poetry, uso das ferramentas, roadmap, contribuição, licença e referências; links e comandos conferidos |

## Cenários

- Dada somente uma ISO não examinada, o relatório mantém identidade e viabilidade como desconhecidas.
- Dado um executável ainda não utilizável, a análise dependente fica bloqueada com pré-requisito claro.
- Dado um teste sintético passando, F003 pode avançar; F004 e a compatibilidade do jogo continuam pendentes.
- Dada uma dependência obrigatória de interpretação/JIT de PPU/SPU, F005 falha até existir alternativa nativa verificada.
- Dado o inventário, lacunas críticas devem ter experimento e impacto antes de declarar avanço.

## Entrada necessária

A investigação aceita a ISO no checkout ou um caminho externo. Para esta rodada de F001/F002, ler o disco em modo de consulta, comparar a identificação de `PARAM.SFO` com `PS3_DISC.SFB`, classificar o cabeçalho de `EBOOT.BIN` e guardar os hashes em relatório local. Distinguir a versão gravada na mídia de uma atualização instalada no console. Um cabeçalho opaco mantém o formato interno em aberto.

Para F003, executar no Windows x64 um teste do tradutor PPU da revisão fixa com instruções sintéticas e resultados esperados. Registrar separadamente geração, compilação e execução. Para F005, localizar no código do candidato os desvios para interpretação antes de escolher qualquer runtime.

Para F008, padronizar o inventário existente. O JSON passa a usar `members` e a classificação desconhecida passa a ser `unknown`. Relatórios locais anteriores podem ser regenerados pelo mesmo comando. Confirmar a identificação e os hashes após a alteração, além das mensagens de erro e ajuda da CLI.

Para F003, usar uma distribuição CPython independente e identificada, com ambiente virtual gerenciado pelo Poetry. Reexecutar o inventário e o ensaio PPU usando `poetry run python` e comparar os resultados. Preservar os registros históricos com o ambiente em que foram executados.

Gerenciar a venv dedicada com Poetry no cache externo ao checkout, conforme solicitação atual do usuário. Versionar `pyproject.toml`, `poetry.toml` e `poetry.lock`. Usar `poetry run` nos comandos correntes e confirmar que o ambiente resolvido está fora do projeto.

Para F003/F008, configurar `virtualenvs.in-project = false`, preparar o ambiente externo com o CPython independente já verificado, validar as ferramentas e remover a pasta `.venv` do checkout. Registrar os pacotes efetivamente instalados e a origem dos módulos importados. Python atende às ferramentas de análise e automação. O executável nativo e os serviços de tempo de execução seguem C/C++ conforme o código recompilado e o runtime avaliado.

Para F008, refatorar `tools/inspect_disc.py` para leitura direta da lógica. Nomear layouts e tamanhos dos registros binários, offsets e limites intermediários. Substituir validações com comparações encadeadas e expressões densas por etapas explícitas. Preservar CLI, funções de entrada existentes, JSON, hashes e rejeição de metadados inválidos. Verificar os limites de SFO/SFB com dados sintéticos e comparar o inventário real antes e depois.

Aplicar o mesmo padrão em `tools/verify_ppu_leaf.py`. Nomear limites numéricos, layouts, offsets, semente e tamanho do corpus. Separar compilação, leitura do executável e execução em funções com responsabilidades claras. Expandir as etapas do driver C++ em nomes e condições legíveis. Preservar seleção, corpus de 1.039 casos com semente 42, mensagens, comando de execução e chaves do relatório. Conferir equivalência do corpus e executar novamente o ensaio nativo.

## Experimento de função real

Entrada local recebida em 03/12/2026, `local/media-check/PS3_GAME/USRDIR/EBOOT.elf`. O cabeçalho ELF foi comparado ao contêiner SELF original e os segmentos foram verificados dentro do arquivo.

Selecionar uma função identificada pela OPD com três instruções, adição imediata ao registrador de argumento, truncamento para 32 bits e retorno. Endereço, bytes, constante e código traduzido permanecem locais. O propósito de alto nível da função permanece desconhecido.

O aceite do experimento exige traduzir essas instruções reais com a revisão fixa do candidato, compilar o corpo emitido com os helpers e contexto PPU dessa revisão e executar no Windows x64. Comparar entradas de fronteira e entradas determinísticas de 64 bits com um oráculo Python que aplica soma e módulo de 32 bits. Conferir preservação do restante do contexto. Registrar separadamente leitura big-endian, tradução, compilação e execução. O ensaio cobre uma função inteira sem acesso à memória, chamadas ou ponto flutuante.

## Avaliação do percurso de inicialização e do runtime

Para T009/F003–F005, rastrear estaticamente o ponto de entrada do ELF, suas primeiras chamadas diretas e imports observados, registrando saltos indiretos e limites da análise. Comparar NIDs com a tabela de handlers gerada pela revisão auditada. Avaliar as imagens SPU extraídas e registrar instruções ou mecanismos ainda sem cobertura antecipada demonstrada.

Preparar LLVM 22.1.8 x64, revisão de ferramenta usada pela CI do candidato, com licença e SHA-256 conferidos. Usar CMake/Ninja disponíveis para compilar o runtime C/C++ da revisão fixa, em diretório local ignorado. Registrar opções de codecs, gráficos e presença de interpretação SPU no build. Testes selecionados devem exercitar componentes nativos com dados sintéticos. O aceite dessa compilação é a biblioteca produzida e os resultados desses testes.

## Apresentação pública

Reorganizar o README em português usando Best-README-Template como referência de estrutura e READMEs de recompilação estática como referência de apresentação. Usar texto original e evidências locais. Identificar pré-requisitos por ferramenta e distinguir o ensaio isolado dos marcos de boot, menu e luta. Conferir links, âncoras e comandos públicos de configuração e teste.
