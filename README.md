# NDSJ-FNR-4-native

Repositório: [gsjonio/NDSJ-FNR-4-native](https://github.com/gsjonio/NDSJ-FNR-4-native).

Pesquisa de um port nativo mínimo de **Fight Night Round 4 para PlayStation 3**, com alvo inicial em **Windows x64**.

**Estado atual: estudo de viabilidade. Mídia identificada, teste sintético PPU executado e uma função real validada isoladamente no Windows x64. Boot, menu e luta do jogo permanecem pendentes.**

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

Mídia identificada como `BLUS30285`, `APP_VER/VERSION 01.00`, com concordância entre PARAM.SFO e PS3_DISC.SFB. Região comercial norte-americana inferida do Title ID. Atualizações instaladas fora do disco permanecem desconhecidas. O ELF descriptografado foi recebido e passou nas verificações estruturais. O inventário inicial identificou 331 imports em 25 bibliotecas, 28.958 entradas de funções pela tabela OPD e 15 imagens SPU embutidas, com 13 conteúdos distintos. A cobertura funcional desses recursos está em investigação.

O [inventário local](tools/inspect_disc.py) usa a venv dedicada gerenciada por Poetry e requer Python 3.11+ e 7-Zip. A [preparação do ambiente](docs/development-environment.md) registra o CPython independente e os comandos reproduzíveis. Execução a partir da raiz do projeto.

```powershell
poetry install
poetry run python tools/inspect_disc.py 'caminho/para/disco.iso' --seven-zip 'caminho/para/7z.exe'
```

O resultado é gravado em `local/disc-inventory.json`, com hashes da ISO e dos três membros examinados. A [validação](specs/001-feasibility/validation.md) registra os comandos executados e a [auditoria](docs/ps3recomp-audit.md) descreve o teste PPU e as restrições do candidato.

Projeto independente, sem afiliação à EA ou à Sony. A licença cobre apenas contribuições originais deste repositório.
