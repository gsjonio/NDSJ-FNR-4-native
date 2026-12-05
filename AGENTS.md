# Instruções do projeto

- Comunique-se em português claro.
- Escreva código, identificadores, comentários, docstrings, mensagens e exceções em inglês.
- Aplique DRY, SOLID e Clean Code com responsabilidades claras, reaproveitamento de lógica e abstrações proporcionais ao problema.
- Prefira nomes descritivos, constantes para estruturas binárias e validações explícitas. Deixe a lógica legível para revisão, com cálculos intermediários nomeados e condições simples.
- Use `tools/inspect_disc.py` como referência de estilo para código novo e refatorações. Expresse a lógica em etapas legíveis, com constantes nomeadas, variáveis intermediárias descritivas e validações separadas. Preserve esse padrão ao aplicar DRY, SOLID e Clean Code.
- Use Poetry para gerenciar o ambiente Python dedicado no cache externo ao checkout, com `virtualenvs.in-project = false`, e execute as ferramentas com `poetry run`.
- Use C/C++ como padrão para os componentes do port, incluindo lógica do jogo, runtime, memória, PPU/SPU, gráficos, áudio e entrada, conforme as interfaces do candidato avaliado.
- Use Python quando necessário para automações de desenvolvimento, como extração, análise com ferramentas existentes, geração de código, build e testes. Justifique seu uso pela tarefa e reaproveite as ferramentas verificadas.
- Oriente otimizações por medições reproduzíveis de CPU, GPU, memória e tempo de frame, preservando a fidelidade do jogo.
- Siga a constituição em `.specify/memory/constitution.md` e o incremento ativo.
- Alvo: Fight Night Round 4 PS3, Windows x64, luta de exibição offline.
- Prefira a menor mudança útil. Não criar launcher, serviços ou frameworks sem necessidade.
- Especifique antes de implementar comportamento; registre evidências depois.
- Diferencie scaffold, teste sintético, boot, menu e jogo funcional.
- Não executar emuladores sem autorização específica nem aceitá-los como dependência final.
- Não inventar resultados, hashes, offsets, imports, engine ou ferramentas disponíveis.
- Material original e derivado do jogo fica local, fora do Git.
- Revise `git diff --cached` e `git ls-files` antes de publicar.
- Verifique licença e fixe revisão antes de integrar código externo.
- Execute tarefas autorizadas sem confirmações repetidas. Pergunte apenas por dados indispensáveis ou mudança de escopo.

## Trabalho com o DevKit

- Comece por `PS3_PROJECT_STATE.md`. Leia o critério ativo e a última evidência vinculada antes de atribuir trabalho.
- O orquestrador seleciona os perfis de `.codex/agents/` pelo nome. Envie objetivo, critério, referências indispensáveis e arquivos atribuídos. Delegue tarefas independentes no mesmo nível, com até três especialistas simultâneos. Os especialistas devolvem o trabalho diretamente ao orquestrador. Ao escalar uma dúvida técnica, envie a reprodução disponível e siga os modelos configurados para o projeto.
- Cada especialista lê o estado e carrega as skills pertinentes de `.agents/skills/`. Devolva entrega, arquivos alterados, descobertas, comando e resultado dos testes, limitações e próxima ação. O orquestrador revisa as evidências, integra as alterações e mantém o estado compartilhado curto.
- Deixe as alterações no checkout. Crie commits apenas quando o usuário pedir.
- Consulte `docs/devkit.md` para validar o cliente, abrir uma análise Ghidra e reproduzir a delegação em uma sessão nova.
