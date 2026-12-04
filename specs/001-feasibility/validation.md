# Validação — 001

Data da rodada: 2026-12-03. Requisitos F001–F003 e investigação parcial de F005/F006.

## Resultado atual

Decisão provisória de continuidade de **prosseguir com lacunas delimitadas para o experimento de função real**. O ELF descriptografado foi recebido e o inventário estático inicial foi executado. A viabilidade do MVP depende da cobertura de imports, SPU e gráficos e da resolução das lacunas encontradas. T009/T011 continuam abertas para a decisão completa.

| Marco | Evidência atual |
| --- | --- |
| Preparação | Constituição e SDD existentes, especificação refinada antes da implementação |
| Identificação da mídia | BLUS30285, APP_VER e VERSION 01.00, Title ID concordante em SFO/SFB |
| Teste sintético | Tradutor PPU compilado para x64 e executado, 1.533 verificações passaram |
| Função real | Corpo de três instruções traduzido e executado em x64, 1.039 casos aprovados |
| Boot / menu / luta | Pendentes |
| Desempenho do jogo | Pendente de execução real e medição |

## Identificação local

A ISO encontrada no checkout possui 4.755.423.232 bytes. SHA-256 calculado inicialmente com Get-FileHash e recalculado pela ferramenta de inventário, com resultados iguais. Todos os hashes ficam em `local/disc-inventory.json`.

- Título em PARAM.SFO: FIGHT NIGHT ROUND 4.
- TITLE_ID: BLUS30285. PS3_DISC.SFB contém BLUS-30285.
- APP_VER e VERSION: 01.00. CATEGORY: DG.
- PS3_SYSTEM_VER: 02.7600, valor de requisito da mídia.
- Região comercial norte-americana inferida do Title ID.
- Atualização instalada no console: desconhecida.
- EBOOT.BIN: 18.743.896 bytes, contêiner SELF, key revision 0x0001.
- `unfself.py --info` da revisão fixa classificou o contêiner como varejo criptografado. A ferramenta oferece reconstrução de fSELF de debug com revisão 0x8000. O cabeçalho ELF interno visível identifica ELF64 big-endian, máquina 21 (PowerPC64). Os segmentos de código continuam sem análise.
- A listagem ISO contém 73 arquivos e 27 diretórios. PRX e imagens SPU embutidas ou em arquivos de recursos permanecem por investigar.

Foi usada a ISO local em modo de leitura. Três membros foram extraídos para `local/media-check` para inspeção, e a ferramenta final usa diretório temporário sob `local/`. O SHA-256 da ISO após a inspeção coincidiu com o inicial.

## Comandos e ambiente

Registro histórico da primeira rodada. Os comandos correntes usam Poetry e estão no guia de ambiente. A localização externa foi validada em T018, ao final deste documento.

Windows 11 x64, build 26300. Python 3.12.13 do LibreOffice. 7-Zip 26.01 x64 já disponível com NVIDIA App. O launcher `py` informou ausência de Python instalado. Os executáveis usados abaixo foram encontrados e executados neste ambiente.

Execução a partir da raiz do projeto.

```powershell
& 'C:/Program Files/LibreOffice/program/python.exe' tools/inspect_disc.py (Get-Item *.iso).FullName --seven-zip 'C:/Program Files/NVIDIA Corporation/NVIDIA App/7z.exe'
if ($LASTEXITCODE -ne 0) { throw 'Inventário falhou' }

& 'C:/Program Files/LibreOffice/program/python.exe' local/ps3recomp/tools/unfself.py local/media-check/PS3_GAME/USRDIR/EBOOT.BIN --info
```

Inventário retornou zero, cruzou Title ID de SFO/SFB e gravou JSON local. Inspeção de SELF retornou zero em modo informativo. O comando `tar -tf` falhou com erro de biblioteca LZMA. A listagem e extração explícitas com `-tiso` no 7-Zip funcionaram.

Nove verificações sintéticas adicionais passaram para o inventário. Foram exercitados SFO válido, SFO vazio, magic incorreto, tamanho de valor fora dos limites, SFB válido, offset SFB fora dos limites e classificação de cabeçalhos ELF, SELF e desconhecido. O ensaio com ISO ausente retornou código 1 e preservou o relatório válido anterior.

## Revisão fixa e ensaio PPU

ps3recomp em `e85647a33ce5f9391788f0e3f52ab395a7fe6a89`, licença principal MIT conferida antes do ensaio. Ferramenta do projeto no commit `bb1f1af`, precedida pela especificação `5ebfa16`.

```powershell
git -C local/ps3recomp rev-parse HEAD
$env:CI = '1'
$env:PYTHONIOENCODING = 'utf-8'
& 'C:/Program Files/LibreOffice/program/python.exe' local/ps3recomp/tools/test_ppu_lift.py
if ($LASTEXITCODE -ne 0) { throw 'Teste PPU falhou' }
```

Resultado observado: 1.202 casos gerados, 1.533 verificações passaram, zero falhas, zero casos pulados, saída zero. MSVC 19.50.35723 compilou e executou o código gerado. `dumpbin /headers` confirmou máquina x64 e PE32+. O log contém avisos C4244 em ppu_vmx.h.

Esse ensaio fornece evidência sintética da tradução PPU. Build do runtime completo e validação SPU continuam pendentes. A [auditoria](../../docs/ps3recomp-audit.md) registra os caminhos de interpretação encontrados e as licenças dos componentes.

## Matriz de lacunas

| Subsistema | Evidência do jogo | Cobertura verificada | Lacuna e próximo experimento |
| --- | --- | --- | --- |
| PPU / VMX / ABI | ELF64 PowerPC64 big-endian, duas regiões carregáveis, 28.958 entradas de função por OPD | Conformidade sintética do candidato | Executar experimento da função selecionada e validar ABI/TOC de percursos maiores |
| Imports / threads / arquivos | 331 imports em 25 bibliotecas, incluindo sysPrxForUser e sys_fs | 301 NIDs nomeados pelo banco do candidato | Auditar implementação e percurso de inicialização, resolver 30 NIDs restantes |
| SPU / SPURS / DMA | 15 imagens embutidas, 13 conteúdos distintos, 13 imports cellSpurs | Código do candidato contém interpretação SPU | Mapear workloads, overlays e destinos e demonstrar cobertura antecipada |
| RSX / shaders | 27 imports cellGcmSys e arquivo de shaders observado na listagem | Pendente de execução real | Identificar formatos e percurso efetivamente usado |
| Áudio / controle | 9 imports cellAudio, 8 cellAdec e 19 sys_io, incluindo cellPadGetData | Pendente de execução real | Validar inicialização, áudio e entrada no percurso do jogo |

## Revisão Git e histórico

- Microcommit `5ebfa16` especificou a identificação local e o aceite do ensaio PPU.
- Microcommit `bb1f1af` implementou o inventário.
- `git diff --cached --check` e revisão do diff da ferramenta passaram.
- `git ls-files` revisado. ISO, membros extraídos e checkout externo ficam ignorados.
- A preparação inicial foi publicada em `b54bce0eb90e468ba20a3333094628a4e498d22f`, com registro em `0c9be41`.
- Os microcommits desta rodada foram preparados para o histórico local.

## Dado indispensável para continuar

Atendido em 03/12/2026. O usuário gerou `EBOOT.elf` na pasta extraída. Os próximos experimentos usam esse arquivo local. A versão do RPCS3 usada pelo usuário permanece desconhecida.

## Padronização do código em inglês

F008/T012, em 03/12/2026. Convenções registradas no microcommit `6ef731a` antes da implementação.

Docstring, ajuda da CLI e exceções do inventário foram traduzidas para inglês. O JSON usa `members` e a classificação de formato desconhecido usa `unknown`. As funções existentes mantêm responsabilidades de parsing, leitura, hash e gravação, com aplicação proporcional de DRY, SOLID e Clean Code.

O inventário foi executado novamente pelo mesmo comando registrado acima. O relatório foi comparado ao anterior após a renomeação de `membros` para `members`. Identificação, tamanhos e hashes coincidiram integralmente. A ajuda da CLI, três mensagens de exceção em entradas inválidas e a classificação `unknown` foram verificadas. O código Python contém apenas caracteres ASCII.

O primeiro comando de verificação tentou iniciar o Python interno do LibreOffice via `sys.executable` e recebeu WinError 5. A verificação completa passou usando o wrapper `C:/Program Files/LibreOffice/program/python.exe`, já utilizado nos comandos anteriores.

## Correção do ambiente Python e adoção do Poetry

T013/F003, em 03/12/2026. Especificação registrada em `6f5e3e5` e ampliada para Poetry em `7cb4f40`.

Foi preparado CPython 3.13.17 x64 independente, pacote NuGet `python` publicado por Python Software Foundation. Versão impressa pelo executável contém `tags/v3.13.17:64e080d`. Metadados e licença PSF foram conferidos, assim como a assinatura Authenticode válida do executável. Origem, hash observado e comandos estão no [ambiente de desenvolvimento](../../docs/development-environment.md).

O ambiente dedicado em `.venv/` foi criado a partir desse CPython. Poetry 2.2.1 foi instalado em ambiente de ferramenta separado em `local/poetry-env/`. `poetry.toml` fixa `virtualenvs.in-project = true`. `pyproject.toml` declara modo de ferramentas e `poetry.lock` registra o conjunto atual, que usa biblioteca padrão.

- `poetry env info --path` apontou para a `.venv` do projeto.
- `poetry lock`, `poetry check --lock` e `poetry install` terminaram com saída zero.
- `poetry run python` confirmou versão 3.13.17, executável em `.venv/Scripts/python.exe` e base em `local/toolchains/python.3.13.17/tools`.
- O inventário foi reexecutado por subprocesso do Python da venv, sob `poetry run`. Metadados, tamanhos e hashes coincidiram integralmente com o relatório anterior.
- O teste PPU repetido sob `poetry run` compilou e executou os 1.202 casos. Resultado de 1.533 verificações aprovadas, zero falhas, zero casos pulados e saída zero.

O sandbox bloqueou a leitura da configuração padrão do Poetry no perfil do usuário. Lock, check, install e teste PPU foram executados com a permissão de ambiente concedida. A comparação do inventário nesse contexto recebeu erro de acesso ao JSON local. A verificação passou dentro do sandbox com `POETRY_CONFIG_DIR` e `POETRY_CACHE_DIR` apontando para diretórios sob `local/`.

O uso inicial do Python do LibreOffice permanece registrado como histórico. A preparação atual é descrita e validada com CPython independente e Poetry.

## Refatoração de legibilidade do inventário

T014/F008, em 03/12/2026. Especificação registrada em `89da061` antes da implementação.

Layouts e tamanhos binários foram nomeados com `struct.Struct`. A validação de SFO agora verifica separadamente assinatura, fim da tabela de entradas, ordem das tabelas e limite do arquivo. Offsets, nomes de campos, tamanhos e limites intermediários usam nomes descritivos. Extração e escrita do relatório foram expandidas em etapas, com reaproveitamento do mapeamento de caminhos extraídos.

Foram adicionados testes sintéticos originais em `tests/test_inspect_disc.py` para os limites refatorados. Execução com Poetry e CPython 3.13.17 x64.

```powershell
poetry run python -m unittest discover -s tests -v
```

Resultado de 18 testes aprovados. Cobertura de cabeçalhos SFO/SFB, registros e valores truncados, formato de texto, capacidade de valores, identificador obrigatório e classificação SELF/SCE/ELF/desconhecido.

Uma comparação local com a implementação anterior executou 737 entradas sintéticas, incluindo truncamentos e mutações com semente 42. Todos os valores retornados e os tipos e mensagens de exceção coincidiram.

O inventário foi executado novamente pelo ponto de entrada da CLI usando `poetry run python tools/inspect_disc.py` com a ISO local e o 7-Zip já registrado. O JSON completo coincidiu com a cópia anterior, incluindo metadados, tamanhos e hashes. Uma entrada ISO ausente retornou erro e preservou o relatório válido byte a byte. Configuração e cache locais do Poetry foram usados conforme a seção anterior.

## ELF recebido e inventário estático inicial

T008 e investigação parcial de T009, em 03/12/2026. Arquivo local de 18.741.464 bytes, ELF64 big-endian, máquina PowerPC64. Os 64 bytes de cabeçalho coincidem com o cabeçalho interno do SELF original. Os oito program headers foram percorridos e seus intervalos de arquivo verificados. SHA-256 e metadados permanecem em `local/analysis-blus30285/elf-identity.json`.

Comandos executados com Poetry 2.2.1, CPython 3.13.17 e a revisão fixa do candidato.

```powershell
poetry run python local/ps3recomp/tools/ppu_loader.py local/media-check/PS3_GAME/USRDIR/EBOOT.elf --output local/analysis-blus30285/ppu
poetry run python local/ps3recomp/tools/prx_analyzer.py local/media-check/PS3_GAME/USRDIR/EBOOT.elf --json
poetry run python local/ps3recomp/tools/extract_spu_images.py local/media-check/PS3_GAME/USRDIR/EBOOT.elf --output local/analysis-blus30285/spu
```

Todos retornaram zero. Relatórios e logs ficaram em `local/analysis-blus30285/`. A saída JSON inicialmente redirecionada pelo Windows PowerShell foi convertida de UTF-16 para UTF-8 para leitura posterior.

Foram observadas duas regiões PT_LOAD, 28.958 descritores OPD com 28.958 endereços de função distintos e 331 imports em 25 bibliotecas. OPD fornece entradas para investigação. Funções descobertas apenas por chamadas diretas, saltos ou código carregado ainda exigem análise complementar.

O analisador de NIDs identificou nomes para 301 imports. Os 30 restantes se distribuem em libad_core (12), libad_async (9), sys_net (4), sceNp (3), cellSysutil (1) e sysPrxForUser (1). A identificação de nomes exige posterior auditoria das implementações e do uso no percurso offline.

O extrator encontrou 15 imagens SPU estruturalmente válidas, totalizando 654.328 bytes, com 13 conteúdos distintos por SHA-256. Também foram identificados imports SPURS de inicialização, workloads, filas de eventos e finalização. Overlays carregados de outros recursos permanecem em aberto.

A primeira função selecionada tem três instruções, realiza soma imediata em r3, truncamento de 32 bits e retorno. Seleção, limites e instruções ficaram em `local/analysis-blus30285/selected-function.json`. A especificação delimita o ensaio de tradução e execução.

## Primeira função real executada em x64

T015/F005/F006, em 03/12/2026, após a especificação `5bfe108`. Procedimento original reproduzível em `tools/verify_ppu_leaf.py`.

```powershell
poetry run python tools/verify_ppu_leaf.py
```

O script verificou a revisão fixa do candidato, leu os bytes reais da função no ELF e conferiu os encodings das três instruções em big-endian. A constante imediata do oráculo foi lida como inteiro de 16 bits com sinal. O tradutor `PPULifter.lift_function` emitiu o corpo completo, sem chamadas ou continuação externa.

O driver usa o contexto `ppu_context.h` e o preâmbulo de helpers emitido pelo candidato, com a mesma adaptação de include usada pelo seu teste de conformidade. A função foi marcada `noinline` no driver. MSVC x64 19.50.35723 compilou com `/O2 /EHsc`. O cabeçalho PE do executável gerado foi verificado como máquina 0x8664.

Foram executados 15 casos de fronteira e 1.024 entradas de 64 bits produzidas com semente 42. As saídas esperadas foram calculadas em Python por soma e máscara de 32 bits e gravadas como dados do driver. Para cada caso, o contexto completo foi comparado byte a byte à cópia esperada, com alteração apenas em r3.

Resultado observado de `Real PPU leaf: 1039 cases passed, full context checked`, saída zero. O comando foi repetido usando o script versionado e apresentou o mesmo resultado. Logs de compilação/execução, driver, binário e hashes ficam em `local/analysis-blus30285/leaf/`.

O ensaio valida a execução isolada do corpo dessa função real para o conjunto de entradas. O propósito de alto nível permanece desconhecido. A referência é a semântica das instruções escolhidas. Comparação com hardware, execução do caller, ABI/TOC de chamadas maiores, memória convidada, ponto flutuante, SPU, boot, menu e luta permanecem pendentes.

## Apresentação pública do README

T016/F009, em 03/12/2026. Especificação registrada em `6237396` antes da edição. A revisão mantém o idioma português e apresenta objetivo, estado verificável, navegação, abordagem técnica, ambiente, comandos, roadmap, contribuição e licença.

A referência estrutural é Best-README-Template, cuja licença Unlicense foi consultada. UnleashedRecomp e Zelda64Recomp foram consultados para organização de requisitos, arquivos locais e desenvolvimento. O texto foi escrito para o estado atual deste projeto, com créditos no README. [Template](https://github.com/othneildrew/Best-README-Template) · [Licença do template](https://github.com/othneildrew/Best-README-Template/blob/main/LICENSE.txt) · [UnleashedRecomp](https://github.com/hedge-dev/UnleashedRecomp) · [Zelda64Recomp](https://github.com/Zelda64Recomp/Zelda64Recomp).

Foram conferidos 31 links e âncoras locais, incluindo navegação HTML, índice Markdown e referências a seções de outros documentos. Cercas de código foram verificadas, assim como a remoção dos campos genéricos do template e a correspondência dos resultados apresentados com as evidências existentes.

Os comandos `poetry install`, `poetry check --lock`, `poetry env info --path` e `poetry run python -m unittest discover -s tests -v` foram executados. Todos retornaram zero, a venv permaneceu dedicada ao projeto e os 18 testes passaram. Configuração e cache locais do Poetry foram usados no sandbox conforme o guia de ambiente.

Os caminhos de ISO e 7-Zip no README são exemplos de configuração. Os ensaios com jogo continuam condicionados aos arquivos locais e aos pré-requisitos descritos. Os resultados da função real foram preservados como evidência já registrada nesta validação.

A primeira frase de `docs/roadmap.md` foi corrigida para refletir a análise do ELF e o ensaio real já executados. O aviso inicial do README informa os marcos pendentes de inicialização, menu e luta.

## Legibilidade do verificador da função PPU

T017/F008, em 03/12/2026. Especificação registrada em `ac873d9` antes da refatoração. O script `tools/verify_ppu_leaf.py` foi alinhado ao estilo do inventário.

Limites de palavras e registradores, semente, tamanho do corpus, layouts binários e offsets receberam nomes explícitos. As validações de seleção e retorno foram separadas. Compilação, leitura/verificação do executável x64 e execução agora possuem funções próprias. O driver C++ usa nomes descritivos para os contextos, caso atual e resultado da comparação.

Comando executado via Poetry 2.2.1 e CPython 3.13.17, com MSVC x64 19.50.35723.

```powershell
poetry run python tools/verify_ppu_leaf.py
```

Resultado de `Real PPU leaf: 1039 cases passed, full context checked`, saída zero. O corpo real da função, sua seleção, a semente, a quantidade de casos e a mensagem final coincidiram com o ensaio anterior.

O corpus completo foi comparado à implementação anterior para seis incrementos, incluindo limites de 16 bits com sinal, zero e o valor da função real. As seis comparações coincidiram. Seis seleções sintéticas também foram comparadas, abrangendo região ausente, tamanho inválido, instruções incompatíveis e sequência válida. Valores retornados e tipos/mensagens de exceção coincidiram.

Probes sintéticos verificaram a aceitação de máquina x64, rejeição de x86, aceitação da saída esperada e rejeição de contagem incorreta. As chaves do JSON e os campos de revisão, hash da função, quantidade de casos, semente, arquitetura, retorno e saída coincidiram com o relatório anterior. Os hashes do driver e do executável foram recalculados após as alterações de legibilidade do código gerado.

## Venv externa e decisão de linguagens

T018/F003/F008, em 03/12/2026. Especificação registrada em `b96f59c` antes da mudança.

A auditoria inicial encontrou `dependencies = []` no pyproject, lockfile com zero pacotes externos do projeto e pip 26.2.2 na antiga venv. Poetry 2.2.1 e suas dependências pertencem ao ambiente próprio em `local/poetry-env/`. Os imports `elf_parser` e `ppu_lifter` foram confirmados no checkout de revisão fixa em `local/ps3recomp/tools/`.

`poetry.toml` passou a usar `virtualenvs.in-project = false`. `poetry env use` selecionou o CPython 3.13.17 independente existente e criou `ndsj-fnr-4-native--9nQZknj-py3.13` sob `%LOCALAPPDATA%/pypoetry/Cache/virtualenvs/`.

Foram executados `poetry install`, `poetry check --lock`, `poetry env info --path`, os 18 testes unitários e o ensaio nativo de 1.039 casos. Todos passaram no ambiente externo. A auditoria desse ambiente encontrou somente pip 26.3 como distribuição instalada.

A função de inventário foi executada via `poetry run python`, com extração temporária, e seu resultado foi comparado ao relatório anterior por SHA-256 de JSON normalizado. Metadados, tamanhos e hashes coincidiram. A comparação por API foi usada porque o contexto externo recebeu erro de acesso ao relatório criado anteriormente no sandbox. Os comandos do ambiente externo exigiram permissão de acesso ao cache e ao interpretador.

Após validar o ambiente externo, o caminho absoluto da pasta `.venv` do checkout foi confirmado, sua raiz foi verificada como diretório regular e a pasta foi removida por solicitação do usuário. A ausência da pasta foi conferida.

As decisões D007/D008 registram Python para análise e automação e C/C++ para código recompilado e runtime. O CMake da revisão fixa do candidato foi consultado localmente e declara C17/C++20. O template por jogo também declara essas linguagens. A ponderação está no [registro de decisões](../../docs/decisions.md#d007--linguagens-das-ferramentas-e-do-port).

## Build do runtime e testes nativos

T019/F003/F005, em 03/12/2026. Especificação registrada em `155c013` e automação reproduzível planejada em `edb8e4d` antes da implementação. Candidato preservado na revisão `e85647a33ce5f9391788f0e3f52ab395a7fe6a89`.

Foi obtido o instalador x64 do LLVM 22.1.8 do release oficial. SHA-256 `16e5709785fef73c854646241c4a92c5cd574318d1b33c63330dd7721903e55c`, igual ao valor fixado pela CI Windows do candidato. O arquivo foi extraído com 7-Zip para `local/toolchains/llvm-22.1.8/`. `clang-cl --version` confirmou 22.1.8, target `x86_64-pc-windows-msvc`, revisão LLVM `ca7933e47d3a3451d81e72ac174dcb5aa28b59d1`. [Release](https://github.com/llvm/llvm-project/releases/tag/llvmorg-22.1.8) · [Licença](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/llvm/LICENSE.TXT).

O build usou CMake/Ninja do Visual Studio Build Tools 18, MSVC/Windows SDK do ambiente verificado e Python da venv externa do Poetry. Configuração Release, testes ligados, Vulkan desligado, FFmpeg runtime desligado e ATRAC LGPL ligado. As fontes Windows/D3D12 participaram do build. A configuração de FFmpeg mantém o caminho por callbacks do candidato.

Resultado inicial de 185 etapas concluídas, biblioteca `ps3recomp_runtime.lib` com 4.879.038 bytes e avisos de compilação registrados. `dumpbin /symbols` confirmou definições de `spu_interp_run` e `spu_interp_run_until` na biblioteca. A presença desses símbolos impede classificar esse build como runtime final do port sem investigar e excluir os percursos de interpretação.

A ferramenta original `tools/verify_runtime.py` reproduziu a configuração, o build e a execução selecionada. O comando completo está no [guia de ambiente](../../docs/development-environment.md#compilar-e-verificar-o-runtime-candidato). Ela confere revisão, alterações nas fontes do build, versão do compilador, retorno de cada etapa e nomes/resultados do JUnit.

Resultado de `Native runtime: 11 selected component tests passed`, saída zero. Testes executados pelo CTest com dados sintéticos.

- `vm_write_watch`, `vm_write_watch_off`, `vm_write_watch_strict` e `vm_preserve`.
- `log_first`, `rsx_present_policy`, `rsx_gpu_wait` e `rsx_fence_wait`.
- `vmx_fmaf`, `vertex_current_color` e `gcm_report_clock`.

O caso `vm_write_watch_strict` possui falha esperada configurada por `WILL_FAIL`. O CTest confirmou aprovação conforme esse contrato. O JUnit registra 11 testes, zero falhas e zero testes pulados. O comando foi repetido após a revisão das verificações de integridade e resultado, com o mesmo resultado.

Um ensaio de rejeição aceitou o JUnit real e rejeitou seis mutações, cobrindo teste ausente, duplicado, falha, erro, teste pulado e status não executado. Os 18 testes existentes de inventário também passaram na venv externa. Comandos, opções, hash da biblioteca e saída ficam em `local/runtime-build-llvm22/result.json`, `configure.log`, `build.log`, `ctest.log` e `native-tests.xml`.

O ensaio não executou código SPU do jogo, testes de interpretador, emulador ou boot. Aprovação desses testes de componentes não valida apresentação D3D12, áudio, compatibilidade do jogo nem desempenho do MVP.

<a id="cobertura-estatica-da-entrada-ppu"></a>

## Cobertura estática da entrada PPU

T020 e investigação parcial de T009, em 03/12/2026. Um percurso estático limitado foi iniciado na entrada de código indicada pelo descritor do ELF. O relatório privado `local/analysis-blus30285/startup-coverage.json` preserva endereços, arestas, imports e motivos de parada.

Limites de 128 funções, profundidade de quatro chamadas e 1.024 instruções por função. Foram visitadas 70 funções e observados 14 imports nesse conjunto de arestas. Permaneceram 86 destinos adiados por profundidade, 15 ocorrências de chamadas indiretas e três ocorrências do limite de instruções. Condições de branch não foram avaliadas e a continuação após chamadas foi explorada estaticamente. Esse conjunto aproxima possíveis percursos iniciais e não comprova quais chamadas o jogo executará.

```powershell
poetry run python local/ps3recomp/tools/gen_hle_nids.py --all --out local/analysis-blus30285/ppu_hle_nids.cpp
```

A tabela gerada contém 1.244 handlers de 93 módulos. Dos 331 imports, 230 aparecem nessa tabela. Uma busca complementar por registros contextuais literais ou por `ps3_compute_nid` nas fontes `.cpp` de `runtime/` encontrou declarações para 45 imports, com sobreposição de 19. Os outros 75 não aparecem nesses dois conjuntos pesquisados. Esses números descrevem declarações encontradas, sem provar vínculo, registro efetivo, ABI ou comportamento correto. Registros dinâmicos, macros e outras fontes exigem conferência posterior.

A inspeção de `runtime/ppu/ppu_sysprx.cpp` confirmou registros separados para TLS, relógio e identificação da thread, além de overrides de mutex. Isso explica por que ausência na tabela gerada não basta para classificar um import como ausente no runtime. Os callbacks de saída `_sys_process_atexitspawn` e `_sys_process_at_Exitspawn` estão associados a `crt_ok`, que devolve sucesso sem implementar o ciclo de vida completo.

Entre os 14 imports da fronteira inicial, `sys_prx_register_library` ficou sem declaração identificada em ambos os conjuntos. A busca por nome e NID nas fontes `runtime/`, `libs/` e na tabela gerada encontrou somente a constante do syscall de registro, sem handler correspondente identificado. O uso real e os dados de entrada ainda precisam ser observados no experimento delimitado de inicialização.

`runtime/ppu/ppu_hle.cpp` retorna `CELL_OK` por padrão para NIDs não registrados. `PS3_HLE_UNRESOLVED=fail` altera o retorno para erro genérico, sem abortar necessariamente a execução. O próximo ensaio deve configurar esse modo e interromper explicitamente ao observar um import não suportado. Um retorno fabricado de sucesso não serve como evidência de compatibilidade.

## Pipeline antecipado SPU

T021/F005/F006, em 03/12/2026. Um primeiro ensaio direto de `spu_lifter.py --auto-functions` retornou zero para as 13 imagens distintas. Esse resultado foi tratado apenas como geração exploratória. O pipeline de inventário e registro aplicou verificações adicionais e rejeitou duas imagens.

```powershell
poetry run python local/ps3recomp/tools/build_spu_workloads.py --input local/media-check/PS3_GAME/USRDIR/EBOOT.elf --lifted local/analysis-blus30285/spu-pipeline --out local/analysis-blus30285/spu-pipeline/spu_workloads.c --title FNR4 --constructor
```

Resultado observado de `0/13 candidates registered; complete=False`, saída 1 e nenhum registro de workloads emitido. O pipeline reconheceu 11 programas geráveis, mas omitiu seus registros porque a cobertura total permaneceu incompleta. A opção de aceitação parcial não foi usada.

As duas rejeições foram registradas no inventário privado.

- Uma imagem tem múltiplos segmentos PT_LOAD executáveis, enquanto o pipeline automático aceita exatamente um.
- Outra produz 20 ocorrências `.word` sem decodificação no caminho desse pipeline. A classificação dessas palavras como código ou dados e a diferença em relação ao ensaio direto continuam em investigação.

Os 11 arquivos C aceitos foram compilados separadamente com clang-cl 22.1.8, `/c /O1 /std:c17 /clang:-msse4.1`, usando os includes `runtime/spu` e `include` da revisão fixa. Todos retornaram zero. Os cabeçalhos COFF dos 11 objetos confirmaram máquina AMD64 `0x8664`. Comandos e resultados estão em `local/analysis-blus30285/compile_spu_trial.py` e `spu-objects/result.json`, com um log por imagem. As fontes e os objetos permanecem locais.

Esse ensaio verificou geração e compilação dos 11 corpos. Não vinculou nem executou os workloads, não comparou seus resultados com hardware e não demonstrou cobertura de overlays, código carregado dinamicamente, canais, DMA ou sincronização SPURS.

<a id="lacunas-e-continuidade-apos-t019t021"></a>

## Lacunas e continuidade após T019–T021

Decisão condicionada registrada em D010. A toolchain nativa está utilizável para experimentos. A cobertura necessária ao MVP continua aberta em T009.

| Lacuna observada | Impacto | Menor verificação seguinte |
| --- | --- | --- |
| `sys_prx_register_library` sem handler identificado na fronteira estática | Possível interrupção durante o CRT | Executar somente o percurso PPU inicial traduzido, com trace e parada no primeiro serviço sem suporte |
| Imports declarados podem ser stubs, no-ops ou ter ABI inadequada | Um registro pode devolver estado insuficiente | Conferir implementação e efeitos dos imports realmente alcançados |
| Duas imagens SPU rejeitadas pelo pipeline | Cobertura antecipada de todos os programas embutidos não demonstrada | Conferir segmentos executáveis e separar código/dados nas rejeições, antes de alterar o tradutor |
| Interpretação SPU incluída no runtime | Build experimental ainda permite caminhos incompatíveis com o produto | Criar guarda de diagnóstico para impedir desvio para interpretação no ensaio real |
| Chamadas indiretas, destinos adiados e overlays ainda não cobertos | A fronteira inicial não representa o jogo completo | Ampliar o conjunto somente a partir de destinos observados ou demonstrados |
| Renderização, áudio, input e tempos de frame do jogo não medidos | Nenhuma evidência de fidelidade ou desempenho do MVP | Avançar para esses testes após um percurso de inicialização verificável |

O próximo experimento é um harness C/C++ de inicialização PPU delimitada, precedido de especificação própria. Deve carregar os segmentos locais, inicializar contexto/TOC/stack conforme o ABI e registrar entradas e limites. Deve parar diante de import, syscall, instrução ou destino sem suporte, impedir interpretação e ter timeout. Sucesso nesse ensaio significa somente alcançar um limite definido e verificável do CRT. Boot completo, menu e luta permanecem marcos distintos.

README, auditoria, tarefas e decisões foram atualizados com esses resultados. Uma verificação percorreu 50 links e âncoras locais da documentação versionada, sem referências ausentes. A revisão de staged tree e arquivos rastreados manteve fontes geradas, objetos, relatórios privados e material do jogo fora do Git.
