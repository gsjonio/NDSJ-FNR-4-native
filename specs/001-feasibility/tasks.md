# Tarefas — 001

## Preparação

- [x] T001 — registrar PS3 como origem e reduzir escopo ao MVP offline. F007.
- [x] T002 — pesquisar fontes primárias e registrar limites. F003/F006.
- [x] T003 — criar prompt, constituição, spec, plano e critérios de aceite. F006/F007.
- [x] T004 — revisar arquivos Git e confirmar repositório público publicado. F002. Publicado em `gsjonio/NDSJ-FNR-4-native`.

## Viabilidade

- [x] T012 — padronizar código e exceções em inglês, registrar DRY/SOLID/Clean Code e validar o inventário. F008. CLI, erros e relatório conferidos; hashes coincidem com a execução anterior.
- [x] T013 — preparar CPython independente e venv gerenciada por Poetry, repetir inventário e teste PPU e atualizar comandos de uso. F003. Poetry 2.2.1, CPython 3.13.17 x64, lock/install/check e ensaios aprovados.
- [x] T014 — refatorar o inventário para lógica explícita e validar limites de SFO/SFB e equivalência do relatório. F008. 18 testes aprovados, 737 comparações equivalentes e inventário real idêntico.
- [x] T016 — reorganizar README com apresentação pública, referências do nicho e verificação de navegação e comandos. F009. 31 links/âncoras locais conferidos, comandos Poetry e 18 testes aprovados.
- [x] T017 — aplicar o padrão de legibilidade do inventário ao ensaio PPU e validar equivalência e execução nativa. F008. Corpus e validações comparados à versão anterior, ensaio x64 com 1.039 casos aprovado.
- [x] T018 — migrar a venv para o cache externo do Poetry, remover a pasta local, auditar pacotes e registrar a decisão de linguagem. F003/F008. Ambiente externo validado, pasta local removida e decisões D007/D008 registradas.

- [x] T005 — obter caminho local e identificar versão, formatos e hashes. F001. BLUS30285, mídia 01.00, SELF de varejo; hashes em `local/disc-inventory.json`. Região comercial inferida do Title ID; atualização instalada desconhecida.
- [x] T006 — fixar revisão do candidato e auditar licença, código e toolchain. F003/F005. Auditoria inicial em `docs/ps3recomp-audit.md`; adoção do runtime condicionada à cobertura do jogo.
- [x] T007 — executar teste sintético e registrar resultado. F003. Conformidade PPU compilada e executada no Windows x64, 1.533 verificações passaram.
- [x] T008 — confirmar executável utilizável; identificar imports, funções e imagens SPU. F001/F004. ELF recebido e validado, inventário estático inicial de 331 imports, 28.958 entradas de função por OPD e 15 imagens SPU.
- [ ] T009 — avaliar cobertura, caminhos de CPU e lacunas do MVP. F004/F005. Matriz inicial após T019–T021 registrada; uso real de imports, chamadas indiretas, overlays e exclusão de interpretação ainda pendentes.
- [x] T019 — compilar o runtime C/C++ da revisão auditada e executar testes nativos selecionados. F003/F005. LLVM 22.1.8, biblioteca Release gerada e 11 testes sintéticos aprovados. Automação em `tools/verify_runtime.py`; interpretação SPU presente na biblioteca experimental.
- [x] T020 — rastrear a entrada PPU e cruzar imports com os handlers do candidato. F004/F005. Fronteira estática limitada de 70 funções e 14 imports; tabela gerada e registros contextuais conferidos, sem presumir compatibilidade.
- [x] T021 — avaliar a tradução antecipada das imagens SPU extraídas e consolidar lacunas para o boot. F005/F006. Pipeline rejeitou duas das 13 imagens; 11 fontes aceitas compilaram para objetos AMD64. Workloads ainda sem execução ou registro completo.
- [x] T010 — especificar experimento de função real com entradas/saídas conhecidas. F005/F006. Função inteira de três instruções, soma/truncamento/retorno, com oráculo independente. Avaliação inicial de T009 permite esse ensaio delimitado.
- [x] T015 — traduzir, compilar e executar a função real selecionada e registrar limites. F005/F006. Código nativo x64 executado, 1.039 casos e preservação do contexto PPU conferidos.
- [x] T011 — registrar decisão de continuidade e menor incremento seguinte. F006/F007. D010 mantém continuidade condicionada à cobertura; próximo experimento é inicialização PPU delimitada, com parada explícita em lacunas e sem interpretação.
- [ ] T022 — especificar e executar o primeiro percurso PPU de inicialização delimitada. F005/F006. Validar contexto/TOC/stack, registrar primeiro serviço ou destino sem suporte e impedir interpretação. Boot completo permanece pendente.

Tarefas pendentes não são promessas de compatibilidade. Não começar novos recursos para contornar um bloqueio de viabilidade.
