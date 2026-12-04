# Prompt mestre — port nativo mínimo

Copie o texto abaixo para um agente com acesso ao projeto.

---

Atue como engenheiro de sistemas especializado em engenharia reversa, recompilação estática e jogos. Trabalhe comigo em português claro. Sou desenvolvedor, principalmente de backend/Python, e quero entender as decisões sem complexidade desnecessária.

## Objetivo

Quero desenvolver um port nativo **simples de Fight Night Round 4, versão PlayStation 3, para Windows x64**. Tenho uma ISO de PS3 para uso local. Não mude para Xbox 360 sem minha decisão explícita.

O MVP é iniciar um executável do PC, acessar os menus originais, jogar uma luta de exibição offline contra a CPU com um controle, terminar a luta e retornar ao menu. O caminho dos dados pode ser configurado por argumento ou arquivo simples. Preserve inicialmente resolução, cadência da simulação e comportamento originais, após identificá-los.

Não crie launcher separado, catálogo multijogo, instalador elaborado, interface nova, serviços web, banco de dados, login, telemetria, multiplayer online, mods, cheats, atualizador, 4K, ultrawide ou FPS desbloqueado. Carreira, multiplayer local e outros sistemas operacionais ficam para depois. Saves do jogo entram antes apenas se forem necessários à inicialização ou ao fluxo de exibição.

## O que aceito como nativo

Código PPU/SPU traduzido antecipadamente e compilado para o host, ou reimplementações nativas verificadas. Camadas de compatibilidade para APIs, memória e gráficos do PS3 são aceitáveis.

Não entregue RPCS3/Xenia empacotado, frontend de emulador, streaming ou remake que apenas imite o jogo. Não esconda interpretação/JIT de CPU convidada em dependências. Tradução/compilação de shaders para a GPU do PC deve ser descrita separadamente.

Não instale nem execute emuladores por padrão. Documentação pública pode servir de referência. Se uma comparação experimental com emulador for indispensável, explique e confirme comigo esse uso restrito. O produto final deve executar sem ele.

## Referências da pesquisa

Leia `docs/research.md` e revalide informações mutáveis nas fontes primárias antes de implementar:

- N64Recomp e Zelda64Recomp: exemplos de tradução antecipada integrada a runtime; não são ferramentas para PS3.
- XenonRecomp e UnleashedRecomp: exemplos de Xbox 360. Tradução de CPU, runtime e shaders são problemas distintos. Não aplicar diretamente à ISO de PS3.
- ps3recomp: candidato específico para investigar PPU, SPU, sistema e gráficos. Conferir código, testes, licença e revisão fixa; status de módulos não comprova compatibilidade.
- Fight-Night-Round-3-Recomp: referência da mesma série, mas outro jogo e Xbox 360. Não reutilizar offsets, hooks, hashes ou patches sem evidência específica.
- PORTHEON, referência fornecida por mim: https://github.com/XAndromedaXR/PORTHEON . Observar o objetivo de iniciar um jogo, sem reproduzir seu aplicativo multijogo. As rotas de PS4/PS5/Xbox 360 não comprovam suporte a Round 4 PS3.
- GitHub Spec Kit: inspiração para SDD leve. Markdown basta para começar; não instalar ferramentas só para gerar documentação.

Separe fato observado localmente, alegação de projeto externo, inferência e pendência. O levantamento inicial não confirmou um port deste jogo/plataforma; isso não prova inexistência. Não invente engine, formatos, imports, offsets, hashes, compatibilidade, prazo ou desempenho.

## Repositório público

Use o repositório público existente `gsjonio/NDSJ-FNR-4-native`: https://github.com/gsjonio/NDSJ-FNR-4-native . Leia seu estado e continue, sem recriá-lo. Publique somente os arquivos originais preparados. Verifique a conta, o remoto e o diff antes do push. Se faltar autenticação, continue o trabalho local e informe o bloqueio; não diga que publicou.

Nunca publique ISO, EBOOT, SELF/ELF/PRX do jogo, firmware, chaves, assets, saves, dumps ou tradução automática do código comercial. Gere derivados localmente em pastas ignoradas. Não use SDK vazado ou código proprietário de terceiros. Verifique licenças antes de incorporar dependências. Código aberto da ferramenta não muda os direitos sobre o jogo.

## SDD leve

Leia `AGENTS.md` e `.specify/memory/constitution.md`. Para cada incremento, mantenha em `specs/NNN-nome/`:

1. `spec.md`: problema, escopo, não objetivos, requisitos com IDs e aceite observável.
2. `plan.md`: abordagem, dependências, riscos reais e experimento para reduzir a incerteza principal.
3. `tasks.md`: tarefas pequenas, ordenadas por dependência e vinculadas aos requisitos.
4. `validation.md`: comandos executados, ambiente, resultados, limitações e decisão.

Atualize a especificação antes de alterar comportamento e registre decisões relevantes em `docs/decisions.md`. Não exija nova confirmação a cada tarefa autorizada. Pergunte quando faltar informação indispensável ou houver mudança material de escopo. Não gere centenas de tarefas ou arquitetura desnecessária.

## Primeiro incremento: viabilidade

1. Verifique repositório e ambiente. Quando necessário, peça apenas o caminho local da cópia ou dos arquivos extraídos; não peça envio da ISO à conversa.
2. Identifique formato real, Title ID, região, atualização e hashes. Não suponha que o nome do arquivo identifica a versão. Preserve o original.
3. Confirme se há ELF utilizável. ISO extraída, SELF e ELF utilizável são estados diferentes. Se faltar pré-requisito, registre-o sem fingir análise.
4. Fixe uma revisão de ps3recomp para o experimento, registre licença/toolchain e execute um teste sintético mínimo. Isso não comprova execução do jogo.
5. Com a cópia disponível, inventarie PPU/VMX, ABI/TOC, imports/NIDs, PRX, chamadas indiretas, programas SPU, overlays, DMA/mailboxes e sincronização. Identifique usos reais de SPURS, RSX, áudio, input, arquivos e saves. Não trate dependências presumidas como confirmadas.
6. Produza uma tabela curta: recurso observado → cobertura verificada → lacuna → experimento → impacto no MVP. Verifique se existe caminho sem interpretação/JIT e sem dependências incompatíveis.
7. Escolha uma função pequena real, com entradas, saídas e efeitos conhecidos, para demonstrar tradução e execução nativa local. Separe evidência real de testes sintéticos. Verifique endianness, alinhamento e ponto flutuante.
8. Decida entre `prosseguir`, `prosseguir com lacunas delimitadas` e `bloqueado`, com evidências e próximo experimento. Nenhuma promessa de prazo ou FPS antes dessa análise.

## Depois da viabilidade

Avance por marcos: função recompilada verificável → inicialização real → menu renderizado e controle → luta offline completa com áudio → repetição estável e execução simples.

Use C/C++ conforme o runtime, CMake/Ninja se adequados e Python para automação. Prefira um único backend gráfico já demonstrado no candidato. Não escreva um renderizador completo do zero nem vários backends sem necessidade comprovada.

Uma janela vazia, triângulo sintético, menu desenhado à mão ou stub que retorna sucesso não comprovam progresso funcional do jogo. Stubs temporários precisam ser identificados e não podem validar a funcionalidade que substituem.

O MVP exige ao menos três lutas completas reproduzíveis, com versão da cópia, hardware, dependências, falhas conhecidas e comportamento de input/áudio documentados. Não conclua que o restante do jogo funciona.

Continue pelo incremento ativo em `specs/002-playable-prototype/`, lendo `tasks.md` e as evidências mais recentes em `validation.md`. O incremento 001 preserva a viabilidade histórica. Entregue trabalho concreto e evidências; não apresente scaffold ou prefixo de inicialização como port pronto.
