# NDSJ-FNR-4-native

Repositório: [gsjonio/NDSJ-FNR-4-native](https://github.com/gsjonio/NDSJ-FNR-4-native).

Pesquisa de um port nativo mínimo de **Fight Night Round 4 para PlayStation 3**, com alvo inicial em **Windows x64**.

**Estado atual: preparação e estudo de viabilidade. Não existe jogo executável, recompilação validada ou compatibilidade confirmada neste projeto.**

## Objetivo mínimo

Abrir o jogo diretamente, acessar os menus originais, jogar uma luta de exibição offline contra a CPU com um controle e retornar ao menu.

Sem launcher separado, catálogo de jogos, online, mods, cheats, atualizador, interface nova, resolução ampliada ou FPS desbloqueado no primeiro escopo.

## Começar

1. Use [PROMPT.md](PROMPT.md) com seu agente de programação.
2. Leia a [constituição](.specify/memory/constitution.md).
3. Continue o [estudo de viabilidade](specs/001-feasibility/spec.md) pelas [tarefas abertas](specs/001-feasibility/tasks.md).

SDD significa **Spec-Driven Development**: especificação → plano → tarefas → implementação → evidência. O processo começa em Markdown, sem exigir instalação do Spec Kit.

| Documento | Finalidade |
| --- | --- |
| [Pesquisa](docs/research.md) | Fontes primárias consultadas em 03/12/2026 e limites das conclusões |
| [Arquitetura](docs/architecture.md) | Fronteiras técnicas e hipóteses a verificar |
| [Roadmap](docs/roadmap.md) | Marcos pequenos com critérios de passagem |
| [Decisões](docs/decisions.md) | Escolhas e motivos |
| [Validação](specs/001-feasibility/validation.md) | O que foi e o que não foi demonstrado |

## Execução nativa

PPU/SPU traduzidos antes da execução e compilados para o PC, com serviços nativos equivalentes. Camadas de compatibilidade de memória, sistema e gráficos são esperadas. O produto não pode depender de RPCS3/Xenia, interpretação de CPU convidada ou recompilação dinâmica para jogar.

[ps3recomp](https://github.com/sp00nznet/ps3recomp) é um candidato a avaliar, não uma dependência já adotada. Nenhum port de Round 4 PS3 foi confirmado no levantamento inicial.

## Dados locais

A cópia do jogo permanece local, de preferência fora do checkout. `local/` é uma alternativa ignorada. ISO, executáveis, firmware, chaves, assets, dumps e código traduzido do jogo não pertencem ao Git público. O .gitignore não substitui revisão antes de publicar.

Title ID, região, atualização, hashes e estado do executável ainda são desconhecidos. Ter uma ISO não significa que seu executável já esteja utilizável pelo recompilador.

Projeto independente, sem afiliação à EA ou à Sony. A licença cobre apenas contribuições originais deste repositório.
