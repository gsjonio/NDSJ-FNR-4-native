<a id="top"></a>

<h1 align="center">NDSJ-FNR-4-native</h1>

<p align="center">
  <strong>Fight Night Round 4 do PlayStation 3 para Windows x64.</strong><br />
  Um port nativo em desenvolvimento por recompilação estática.
</p>

<p align="center">
  <a href="specs/002-playable-prototype/validation.md">Resultados verificados</a>
  ·
  <a href="docs/roadmap.md">Roadmap</a>
  ·
  <a href="https://github.com/gsjonio/NDSJ-FNR-4-native/issues">Discussões e problemas</a>
</p>

> [!IMPORTANT]
> **Progresso verificado: 20%, quatro de vinte critérios concluídos.** O executável x64 já executa um prefixo real da inicialização com argumentos, TLS e serviços nativos. Boot completo, menu e luta permanecem pendentes.

<details>
  <summary>Índice</summary>

- [Sobre o projeto](#sobre-o-projeto)
- [DevKit para Codex](#devkit-para-codex)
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

## DevKit para Codex

Abra a raiz do repositório no Codex e peça que retome a partir de `PS3_PROJECT_STATE.md`. A sessão principal distribui tarefas entre oito especialistas e carrega a skill correspondente. Para conferir o que o cliente reconhece, execute `poetry run python tools/verify_devkit.py`.

O guia mostra como delegar uma revisão somente leitura e usar GhidraMCP com um ELF sintético ou com a cópia preparada do jogo. [Guia do DevKit](docs/devkit.md) · [Estado compartilhado](PS3_PROJECT_STATE.md) · [Validação do M0](specs/003-devkit-foundation/validation.md)

## Estado atual

Última atualização das evidências em **05/12/2026**. O percentual acompanha critérios de aceite, sem estimar tempo restante.

| Etapa | Resultado observado |
| --- | --- |
| Identificação da cópia | Metadados conferidos e hashes registrados localmente |
| Inventário do executável | 331 imports em 25 bibliotecas e 28.958 entradas de funções pela tabela OPD |
| Programas SPU embutidos | 15 imagens extraídas, com 13 conteúdos distintos |
| Conformidade PPU sintética | 1.533 verificações aprovadas no Windows x64 |
| Primeira função real | Três instruções traduzidas e executadas em x64, com 1.039 casos aprovados |
| Runtime candidato | Biblioteca C/C++ compilada com LLVM 22.1.8 e 11 testes nativos sintéticos aprovados |
| Tradução SPU | 12 imagens compiladas para objetos x64 em ensaios locais. A imagem restante tem 20 palavras sem classificação segura. |
| Pipeline integrado | Dados locais preparados com manifesto; builds CMake `diagnostic` e `release` validados |
| Prefixo real da inicialização | Ambos os presets retornaram da criação de semáforo e reproduziram a parada controlada de 256 intervalos. O ensaio OPD isolado de 481 intervalos avançou até uma chamada interna do 73º inicializador. |
| Verificação do host | 16 testes CTest por preset e 25 testes Python |
| Boot completo, menu e luta | Pendentes de implementação e validação |

A função isolada foi testada com um oráculo de semântica e verificação do contexto PPU. O host atual avança por código original recompilado, incluindo reservas atômicas, e para explicitamente em lacunas. Lock/unlock e o alocador já foram alcançados no prefixo real; políticas de prioridade e threads convidados continuam pendentes. Testes sintéticos de memória, concorrência e relógio complementam o trace real; esses resultados não comprovam uma luta funcional. [Evidências atuais](specs/002-playable-prototype/validation.md) · [Ensaios de viabilidade](specs/001-feasibility/validation.md).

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
| Visual Studio Build Tools x64 e Windows SDK | Bibliotecas e ferramentas de build Windows |
| LLVM 22.1.8, CMake e Ninja | Compilação C/C++ do host |
| ELF descriptografado e candidato na revisão auditada | Geração antecipada do trecho real |

O ambiente verificado usa **CPython 3.13.17 x64**, **Poetry 2.2.1**, **7-Zip 26.01** e **MSVC 19.50.35723**. Os requisitos de CPU, GPU e memória para jogar serão definidos após execução e medição do fluxo completo.

O [guia de ambiente](docs/development-environment.md#compilar-e-executar-o-prefixo-nativo) documenta o pipeline atual. O build experimental da biblioteca completa do candidato é um ensaio separado e não é vinculado ao host atual.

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

### Compilar o host e verificar a inicialização

Prepare os dados da cópia BLUS30285 e informe o ELF descriptografado. Ajuste os caminhos do 7-Zip e Visual Studio à instalação local.

```powershell
poetry run python tools/prepare_game.py 'C:/Games/FNR4/disc.iso' --elf 'C:/Games/FNR4/EBOOT.elf' --seven-zip 'C:/Tools/7-Zip/7z.exe'
$visualStudioCMakeDirectory = 'C:/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake'
poetry run python tools/build_port.py --cmake "$visualStudioCMakeDirectory/CMake/bin/cmake.exe" --ninja "$visualStudioCMakeDirectory/Ninja/ninja.exe"
poetry run python tools/trace_startup.py
```

O build gera código local, compila o host, exige os testes CTest e valida os dados reais. O trace executa somente o trecho disponível, com timeout e parada nas dependências ausentes. Código de saída **2** indica parada de diagnóstico, não boot concluído. Logs e resultados ficam em `local/build/diagnostic/` e `local/startup-trace/diagnostic/`. O [guia de ambiente](docs/development-environment.md#compilar-e-executar-o-prefixo-nativo) explica os modos, Release e ampliação controlada.

### Manter os dados do jogo locais

Use os arquivos da sua própria cópia e mantenha ISO, ELF, firmware, chaves, assets, dumps e código traduzido em pastas locais ignoradas pelo Git. A pasta `local/` está preparada para esse trabalho. Revise o conteúdo staged antes de qualquer publicação.

## Roadmap

- [x] Identificar a mídia e preparar o ambiente de desenvolvimento.
- [x] Executar testes sintéticos e uma função real isolada em Windows x64.
- [x] Preparar dados, integrar o build e validar o contexto do prefixo PPU real.
- [ ] Avaliar a cobertura dos serviços importados e dos percursos PPU/SPU necessários.
- [ ] Completar o boot instrumentado até os subsistemas gráficos/SPU.
- [ ] Renderizar e operar os menus originais com um controle.
- [ ] Completar uma luta de exibição com imagem, áudio e entrada corretos.
- [ ] Repetir três lutas completas e registrar estabilidade e desempenho.

Cada marco tem critérios de aceite e evidências próprios. O trabalho atual amplia os serviços realmente alcançados no boot; continuam abertas duas rejeições do pipeline SPU e a integração gráfica/áudio/entrada. [Roadmap detalhado](docs/roadmap.md).

<a id="documentacao"></a>

## Documentação

| Documento | Conteúdo |
| --- | --- |
| [Ambiente de desenvolvimento](docs/development-environment.md) | CPython, Poetry e comandos reproduzíveis |
| [Especificação ativa](specs/002-playable-prototype/spec.md) | Protótipo e critérios de aceite |
| [Tarefas](specs/002-playable-prototype/tasks.md) | Vinte critérios com progresso verificável |
| [Validação](specs/002-playable-prototype/validation.md) | Resultados, comandos e limitações atuais |
| [Arquitetura](docs/architecture.md) | Responsabilidades e fronteiras técnicas |
| [Decisões](docs/decisions.md) | Escolhas arquiteturais e seus motivos |
| [Pesquisa](docs/research.md) | Referências técnicas consultadas |
| [Prompt de continuidade](PROMPT.md) | Contexto para retomar o desenvolvimento |

## Contribuir

O projeto usa **Spec-Driven Development (SDD)**, com especificação, plano, tarefas, implementação e evidências por incremento. Comece pelas tarefas abertas e mantenha mudanças pequenas e revisáveis.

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
