<a id="top"></a>

<h1 align="center">NDSJ-FNR-4-native</h1>

<p align="center">
  <strong>Fight Night Round 4 do PlayStation 3 para Windows x64.</strong><br />
  Um port nativo em desenvolvimento por recompilação estática.
</p>

<p align="center">
  <a href="specs/001-feasibility/validation.md">Resultados verificados</a>
  ·
  <a href="docs/roadmap.md">Roadmap</a>
  ·
  <a href="https://github.com/gsjonio/NDSJ-FNR-4-native/issues">Discussões e problemas</a>
</p>

> [!IMPORTANT]
> **Fase atual — pesquisa e desenvolvimento.** Uma função real do jogo foi traduzida, compilada e executada isoladamente no Windows x64. Inicialização do jogo, menu e luta permanecem pendentes.

<details>
  <summary>Índice</summary>

- [Sobre o projeto](#sobre-o-projeto)
- [Estado atual](#estado-atual)
- [Abordagem técnica](#abordagem-tecnica)
- [Desenvolvimento](#desenvolvimento)
- [Usar as ferramentas](#usar-as-ferramentas)
- [Roadmap](#roadmap)
- [Documentação](#documentacao)
- [Contribuir](#contribuir)
- [Licença e créditos](#licenca-e-creditos)

</details>

## Sobre o projeto

O NDSJ-FNR-4-native investiga a execução nativa de **Fight Night Round 4, versão PlayStation 3**, no PC. O primeiro objetivo jogável é acessar os menus originais, disputar uma luta de exibição offline contra a CPU com um controle, terminar a luta e retornar ao menu.

O desenvolvimento prioriza fidelidade de simulação, imagem, áudio e entrada. A resolução e a cadência originais serão a referência inicial. As otimizações serão orientadas por medições dos percursos que estiverem funcionando.

| Referência do trabalho | Alvo inicial |
| --- | --- |
| Jogo de origem | Fight Night Round 4 para PlayStation 3 |
| Cópia analisada | BLUS30285, mídia 01.00 |
| Plataforma de destino | Windows x64 |
| Primeiro fluxo jogável | Exibição offline contra a CPU |
| Critério de repetibilidade | Três lutas completas com resultado e retorno ao menu |

## Estado atual

Última atualização das evidências em **03/12/2026**.

| Etapa | Resultado observado |
| --- | --- |
| Identificação da cópia | Metadados conferidos e hashes registrados localmente |
| Inventário do executável | 331 imports em 25 bibliotecas e 28.958 entradas de funções pela tabela OPD |
| Programas SPU embutidos | 15 imagens extraídas, com 13 conteúdos distintos |
| Conformidade PPU sintética | 1.533 verificações aprovadas no Windows x64 |
| Primeira função real | Três instruções traduzidas e executadas em x64, com 1.039 casos aprovados |
| Runtime candidato | Biblioteca C/C++ compilada com LLVM 22.1.8 e 11 testes nativos sintéticos aprovados |
| Tradução SPU | 11 imagens compiladas para objetos x64; duas imagens com lacunas no pipeline |
| Inicialização, menu e luta | Pendentes de implementação e validação |

A função real foi testada isoladamente com um oráculo de semântica das instruções e verificação do contexto PPU. Seu propósito dentro do jogo ainda está em investigação. Os resultados e os limites de cada ensaio estão no registro de validação. [Consultar evidências](specs/001-feasibility/validation.md).

<a id="abordagem-tecnica"></a>

## Abordagem técnica

A rota investigada traduz antecipadamente o código PPU e SPU do jogo para código compilável no PC. Um runtime deverá oferecer os serviços de memória, sistema, gráficos, áudio e controle necessários ao fluxo de exibição.

O objetivo do executável final é executar código nativo, com cobertura antecipada das CPUs convidadas. A análise atual verifica chamadas indiretas, workloads SPU, overlays e serviços importados antes da integração de um runtime.

Python atende às ferramentas de inventário, análise, geração e automação. O código recompilado e os serviços de tempo de execução seguem C/C++, compatível com o candidato avaliado. A decisão considera o reaproveitamento das ferramentas já verificadas e o código nativo que o ensaio realmente executa. [Decisão de linguagem](docs/decisions.md#d007--linguagens-das-ferramentas-e-do-port).

O candidato avaliado é ps3recomp, na revisão fixa registrada na auditoria. Suas ferramentas já participaram dos ensaios PPU. A adoção do runtime depende da cobertura do jogo e dos caminhos de interpretação SPU identificados no código do candidato. [Auditoria técnica](docs/ps3recomp-audit.md).

## Desenvolvimento

### Pré-requisitos

| Ferramenta ou dado | Finalidade |
| --- | --- |
| Windows x64 e Git | Ambiente inicial e checkout do projeto |
| CPython independente, versão 3.11 ou superior | Ferramentas de análise e testes |
| Poetry | Gerenciamento da venv dedicada no cache externo ao checkout |
| 7-Zip | Leitura da ISO pela ferramenta de inventário |
| Cópia local do jogo | Inventário e experimentos com código real |
| MSVC x64 e candidato na revisão auditada | Compilação do ensaio da função PPU |

O ambiente verificado usa **CPython 3.13.17 x64**, **Poetry 2.2.1**, **7-Zip 26.01** e **MSVC 19.50.35723**. Os requisitos de CPU, GPU e memória para jogar serão definidos após execução e medição do fluxo completo.

O ensaio do runtime requer também **LLVM 22.1.8**, CMake, Ninja e Windows SDK. O comando reproduzível e as opções desse build estão no [guia de ambiente](docs/development-environment.md#compilar-e-verificar-o-runtime-candidato).

### Preparar o checkout

Com Git, CPython e Poetry disponíveis, execute no PowerShell.

```powershell
git clone https://github.com/gsjonio/NDSJ-FNR-4-native.git
cd NDSJ-FNR-4-native
poetry install
poetry check --lock
poetry env info --path
```

O ambiente resolvido pelo Poetry fica no cache externo ao checkout, conforme `virtualenvs.in-project = false`. O guia de ambiente documenta a distribuição CPython, a instalação isolada do Poetry e a origem das dependências usadas. [Preparar o ambiente](docs/development-environment.md).

### Executar os testes das ferramentas

Os testes abaixo usam dados sintéticos originais e podem ser executados após preparar o ambiente.

```powershell
poetry run python -m unittest discover -s tests -v
```

## Usar as ferramentas

### Identificar uma cópia local

Ajuste os caminhos de entrada e do 7-Zip para o seu ambiente.

```powershell
poetry run python tools/inspect_disc.py 'C:\Games\FNR4\disc.iso' --seven-zip 'C:\Tools\7-Zip\7z.exe'
```

A ferramenta cruza o Title ID de `PARAM.SFO` e `PS3_DISC.SFB`, identifica o contêiner de `EBOOT.BIN` e calcula os hashes. O relatório é gravado em `local/disc-inventory.json`.

### Reproduzir o ensaio da função real

Este comando depende do ELF da cópia analisada, da seleção de função já preparada em `local/analysis-blus30285/`, do checkout auditado em `local/ps3recomp/` e do compilador MSVC x64.

```powershell
poetry run python tools/verify_ppu_leaf.py
```

O script gera o driver, compila um executável x64 e compara as saídas com o oráculo. O código traduzido, o executável e os resultados ficam em `local/analysis-blus30285/leaf/`. A preparação e os limites desse experimento estão descritos na validação. [Procedimento do ensaio](specs/001-feasibility/validation.md#primeira-função-real-executada-em-x64).

### Manter os dados do jogo locais

Use os arquivos da sua própria cópia e mantenha ISO, ELF, firmware, chaves, assets, dumps e código traduzido em pastas locais ignoradas pelo Git. A pasta `local/` está preparada para esse trabalho. Revise o conteúdo staged antes de qualquer publicação.

## Roadmap

- [x] Identificar a mídia e preparar o ambiente de desenvolvimento.
- [x] Executar testes sintéticos e uma função real isolada em Windows x64.
- [ ] Avaliar a cobertura dos serviços importados e dos percursos PPU/SPU necessários.
- [ ] Alcançar a inicialização real instrumentada.
- [ ] Renderizar e operar os menus originais com um controle.
- [ ] Completar uma luta de exibição com imagem, áudio e entrada corretos.
- [ ] Repetir três lutas completas e registrar estabilidade e desempenho.

Cada marco tem critérios de aceite e evidências próprios. O próximo trabalho de viabilidade inclui 30 NIDs ainda sem nome no banco do candidato e a cobertura estática dos programas SPU. [Roadmap detalhado](docs/roadmap.md).

<a id="documentacao"></a>

## Documentação

| Documento | Conteúdo |
| --- | --- |
| [Ambiente de desenvolvimento](docs/development-environment.md) | CPython, Poetry e comandos reproduzíveis |
| [Especificação ativa](specs/001-feasibility/spec.md) | Requisitos e critérios de aceite |
| [Tarefas](specs/001-feasibility/tasks.md) | Trabalho concluído e pendências |
| [Validação](specs/001-feasibility/validation.md) | Resultados, comandos e limitações |
| [Arquitetura](docs/architecture.md) | Responsabilidades e fronteiras técnicas |
| [Decisões](docs/decisions.md) | Escolhas arquiteturais e seus motivos |
| [Pesquisa](docs/research.md) | Referências técnicas consultadas |
| [Prompt de continuidade](PROMPT.md) | Contexto para retomar o desenvolvimento |

## Contribuir

O projeto usa **Spec-Driven Development (SDD)**, com especificação, plano, tarefas, implementação e evidências por incremento. Comece pelas tarefas abertas e mantenha mudanças pequenas, revisáveis e registradas em microcommits.

Código, identificadores, comentários e exceções seguem o padrão em inglês. DRY, SOLID e Clean Code orientam a organização, com nomes descritivos e validações explícitas.

Relatos de problemas devem incluir comando executado, ambiente, resultado esperado e erro observado, com logs revisados para preservar os dados locais do jogo. Leia as regras antes de abrir uma contribuição. [Guia de contribuição](CONTRIBUTING.md) · [Instruções do projeto](AGENTS.md) · [Constituição](.specify/memory/constitution.md) · [Abrir uma issue](https://github.com/gsjonio/NDSJ-FNR-4-native/issues/new).

<a id="licenca-e-creditos"></a>

## Licença e créditos

As contribuições originais deste repositório seguem a licença MIT. Ferramentas e componentes externos mantêm suas licenças e avisos. [Licença do projeto](LICENSE) · [Dependências e atribuições](THIRD_PARTY_NOTICES.md).

Projeto independente. Fight Night Round 4, suas marcas, código e assets pertencem aos respectivos titulares.

A estrutura deste README foi adaptada a partir de Best-README-Template, disponibilizado sob Unlicense. [Template de referência](https://github.com/othneildrew/Best-README-Template).

A organização das informações de versão, arquivos locais e desenvolvimento também considera READMEs de projetos de recompilação estática. [UnleashedRecomp](https://github.com/hedge-dev/UnleashedRecomp) · [Zelda64Recomp](https://github.com/Zelda64Recomp/Zelda64Recomp).

As ferramentas PPU/SPU avaliadas vêm de ps3recomp, com revisão e licença registradas na auditoria. [Projeto ps3recomp](https://github.com/sp00nznet/ps3recomp) · [Auditoria local](docs/ps3recomp-audit.md).

<p align="right"><a href="#top">Voltar ao início</a></p>
