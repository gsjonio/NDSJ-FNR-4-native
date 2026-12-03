# Instruções do projeto

- Comunique-se em português claro.
- Escreva código, identificadores, comentários, docstrings, mensagens e exceções em inglês.
- Aplique DRY, SOLID e Clean Code com responsabilidades claras, reaproveitamento de lógica e abstrações proporcionais ao problema.
- Prefira nomes descritivos, constantes para estruturas binárias e validações explícitas. Deixe a lógica legível para revisão, com cálculos intermediários nomeados e condições simples.
- Use `tools/inspect_disc.py` como referência de estilo para código novo e refatorações. Expresse a lógica em etapas legíveis, com constantes nomeadas, variáveis intermediárias descritivas e validações separadas. Preserve esse padrão ao aplicar DRY, SOLID e Clean Code.
- Use Poetry para gerenciar o ambiente Python dedicado no cache externo ao checkout, com `virtualenvs.in-project = false`, e execute as ferramentas com `poetry run`.
- Use Python para análise, geração e automação de desenvolvimento. O executável do jogo e os serviços de tempo de execução seguem C/C++ compatível com o runtime avaliado.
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
