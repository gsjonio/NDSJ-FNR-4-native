# Validação — 001

Data inicial: 2026-12-03.

## Evidência disponível

- Usuário confirmou que sua ISO é da versão PlayStation 3.
- Usuário pediu escopo menor que o PORTHEON.
- Pesquisa primária documentada em `docs/research.md`.
- Documentos e política de arquivos locais preparados.

## Não executado

- Leitura da ISO, identificação de Title ID/região/update ou cálculo de hashes.
- Extração/análise de executáveis ou assets.
- Build de ps3recomp ou auditoria de uma revisão fixa.
- Teste sintético, recompilação de função real, boot, menu ou luta.
- Medição de desempenho, fidelidade ou compatibilidade.

## Resultado atual

**Viabilidade técnica ainda não determinada.** O scaffold documenta o processo e não é um port.

Não há falha do jogo observada: ele ainda não foi testado.

## Verificação do scaffold

- `git diff --cached --check`: sem erros de whitespace.
- Inventário Git: 18 arquivos, todos texto UTF-8; nenhum binário do jogo.
- Verificação dos links Markdown locais: nenhum destino ausente.
- `git check-ignore`: confirmou exclusão de exemplos de ISO, EBOOT, firmware, código gerado, pasta local e `.env`.
- Nenhum teste de runtime foi executado, pois esta entrega contém documentação e configuração Git.
- Publicação remota confirmada em [gsjonio/NDSJ-FNR-4-native](https://github.com/gsjonio/NDSJ-FNR-4-native), com visibilidade pública e branch `main`.
- Estrutura inicial publicada no commit `b54bce0eb90e468ba20a3333094628a4e498d22f`; a atualização deste registro conclui a tarefa T004.

## Modelo para próximos registros

- Requisito / tarefa:
- Commit do projeto e dependências:
- Versão da cópia (sem anexar dados):
- Ambiente e comando:
- Resultado observado:
- Sintético ou jogo real:
- Limitações:
- Decisão / próximo passo:
