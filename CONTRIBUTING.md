# Contribuir

Comece pela tarefa aberta do incremento ativo. Mantenha mudanças pequenas vinculadas a requisitos.

Atualize especificação e plano antes de implementar comportamento. Registre validação, resultados e limites depois. Correções pequenas podem usar o incremento existente.

Não envie arquivos do jogo, dumps, firmware, chaves, SDKs proprietários ou código gerado do jogo. Fixtures públicas devem ser sintéticas e originais. Revise logs para remover caminhos pessoais e bytes proprietários.

Antes de publicar, examine `git status --short`, `git diff --cached --stat`, `git diff --cached` e `git ls-files`. Não force a inclusão de material ignorado. Testes dependentes do jogo serão locais; futura CI pública usará apenas fixtures redistribuíveis.

Código externo exige origem, revisão, licença e avisos registrados em `THIRD_PARTY_NOTICES.md`.
