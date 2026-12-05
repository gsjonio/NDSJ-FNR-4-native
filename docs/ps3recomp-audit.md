# Auditoria inicial do candidato

Data de execução local: 03/12/2026. Requisito F003, investigação parcial de F005.

Revisão avaliada de [ps3recomp](https://github.com/sp00nznet/ps3recomp/tree/e85647a33ce5f9391788f0e3f52ab395a7fe6a89) fixada em `e85647a33ce5f9391788f0e3f52ab395a7fe6a89`. Checkout de experimento em `local/ps3recomp`. As alterações geradas pelo teste em `scratch/` permanecem nesse checkout.

## Teste PPU inicial

Registro histórico da primeira execução. O ambiente atual usa CPython independente e Poetry, conforme revalidação abaixo.

Windows 11 x64, build 26300. Python 3.12.13 já disponível no LibreOffice. MSVC x64 19.50.35723, localizado pelo próprio teste via `vcvars64.bat`. Execução a partir da raiz do projeto.

```powershell
$env:CI = '1'
$env:PYTHONIOENCODING = 'utf-8'
& 'C:/Program Files/LibreOffice/program/python.exe' local/ps3recomp/tools/test_ppu_lift.py
if ($LASTEXITCODE -ne 0) { throw 'Teste PPU falhou' }
```

O teste gerou 1.202 casos, compilou `scratch/ppu_conformance.cpp` com `cl /O1 /W3` e executou o binário. Resultado observado: 1.533 verificações passaram, zero falhas e zero casos pulados. `dumpbin /headers` confirmou PE32+ com máquina x64. O log e o executável permanecem em `local/ps3recomp/scratch/`.

O compilador emitiu avisos C4244 no cabeçalho `runtime/ppu/ppu_vmx.h`. O teste retornou zero. O escopo executado cobre instruções sintéticas, operações VMX e verificações de barreiras conforme o conjunto desse teste. A cobertura de instruções do FNR4 depende da análise do executável.

## Revalidação com Poetry

Em 03/12/2026, o mesmo teste foi repetido com `poetry run python local/ps3recomp/tools/test_ppu_lift.py`, usando Poetry 2.2.1 e CPython 3.13.17 x64 independente na `.venv` dedicada. Resultado observado de 1.533 verificações aprovadas, zero falhas, zero casos pulados e saída zero. A [preparação do ambiente](development-environment.md) contém os comandos atuais.

## Execução nativa e riscos

| Evidência na revisão fixa | Consequência para o MVP | Experimento necessário |
| --- | --- | --- |
| `tools/ppu_lifter.py` emite código C e o teste o compila e executa | O caminho antecipado PPU passou no conjunto sintético executado | Selecionar função real após obter ELF utilizável |
| `runtime/spu/spu_channels.c`, linha 2473, contém microinterpretador para código gerado no local store | Exige auditoria dos programas e overlays SPU realmente usados | Inventariar imagens e destinos de salto do FNR4 |
| Mesmo arquivo, linha 2675, chama `spu_interp_run_until` ao sair do conjunto de instruções do microinterpretador | Há caminho de interpretação independente da opção abaixo | Demonstrar cobertura antecipada ou substituição equivalente de cada percurso necessário |
| Mesmo arquivo, linhas 2955–2972, oferece `SPU_INTERP_UNLIFTED` e chama `spu_interp_run` | A configuração pode ativar interpretação de código carregado | Verificar todos os módulos necessários antes de adotar o runtime |
| `CMakeLists.txt`, linhas 130–146, inclui fontes de runtime por glob | Build genérico inclui fontes SPU que precisam de auditoria | Delimitar fontes do futuro executável e detectar qualquer desvio para interpretação |
| `CMakeLists.txt`, linhas 429–441, declara build completo com MSVC sem suporte e orienta clang-cl | O compilador do ensaio PPU satisfaz apenas esse ensaio | Preparar clang-cl para um build completo quando ele contribuir ao experimento real |

Ocorrência desses caminhos no código do candidato foi observada. Uso deles pelo FNR4 permanece desconhecido. O teste desta rodada executou somente o tradutor PPU e seu conjunto de conformidade.

## Licenças e integração

Licença principal MIT, copyright 2026 Ned Heller / sp00nznet, conferida em `LICENSE` da revisão fixa. O subconjunto usado no ensaio é composto pelas ferramentas Python PPU e cabeçalhos `runtime/ppu`.

O checkout também contém `third_party/at3_standalone`, declarado LGPL-2.1-or-later no README e nos cabeçalhos, com `COPYING.LGPLv2.1`, e SMAA com aviso permissivo próprio em `third_party/smaa/LICENSE.txt`. O componente ATRAC registra origem PPSSPP, revisão `ebc151f8f28beca7c07c9ec5d183fc6171c4a1fc`. Ambos ficaram fora do ensaio PPU. Uma futura integração de áudio exige decidir vínculo, distribuição e preservação desses avisos.

Decisão desta rodada: manter ps3recomp como candidato de experimento. A integração do runtime ao produto depende das evidências do jogo e da resolução dos caminhos de interpretação necessários.

## Build completo da biblioteca candidata

Em 03/12/2026, LLVM 22.1.8 x64 foi obtido do [release oficial](https://github.com/llvm/llvm-project/releases/tag/llvmorg-22.1.8), com licença Apache-2.0 e exceções LLVM. O SHA-256 do instalador coincidiu com o valor fixado pela CI Windows do candidato. Revisão, hash e comandos estão na [validação](../specs/001-feasibility/validation.md#build-do-runtime-e-testes-nativos).

O runtime C17/C++20 compilou com clang-cl, CMake/Ninja e Windows SDK. O build Release ligou ATRAC LGPL e os testes, desativou Vulkan e FFmpeg runtime e incluiu as fontes Windows/D3D12. A biblioteca local passou por 11 testes nativos selecionados, executados com dados sintéticos. A automação original está em `tools/verify_runtime.py` e o [guia de ambiente](development-environment.md#compilar-e-verificar-o-runtime-candidato) documenta seu uso.

`dumpbin` confirmou que a biblioteca produzida define `spu_interp_run` e `spu_interp_run_until`. A compilação verifica a disponibilidade da toolchain e desses componentes. A adoção no port permanece condicionada à cobertura e à exclusão dos percursos de interpretação necessários ao jogo. Esse build também inclui o componente ATRAC LGPL descrito acima, sem distribuição de binários.

## Cobertura inicial PPU/SPU

A fronteira estática da entrada PPU percorreu 70 funções com limites explícitos e observou 14 imports. A tabela gerada contém 230 dos 331 imports do jogo. Há registros contextuais separados no runtime, inclusive TLS, relógio, thread e mutex. Presença de registro não comprova implementação correta. `sys_prx_register_library` ficou sem handler identificado na fronteira pesquisada. Chamadas indiretas e destinos adiados impedem tratar esse levantamento como cobertura completa.

O dispatcher `runtime/ppu/ppu_hle.cpp` devolve sucesso por padrão para NIDs não registrados. O modo `PS3_HLE_UNRESOLVED=fail` devolve erro genérico. O próximo ensaio precisa configurar esse modo e parar explicitamente ao observar uma lacuna, pois a configuração por si só não aborta necessariamente a execução.

O pipeline estrito `build_spu_workloads.py --input` rejeitou duas das 13 imagens SPU distintas. Uma possui múltiplos segmentos executáveis e outra emitiu 20 palavras sem decodificação. As 11 fontes aceitas compilaram para objetos AMD64. O pipeline omitiu todos os registros porque a cobertura permaneceu incompleta. Workloads, DMA, sincronização e overlays ainda não foram executados ou validados.

Relatórios, comandos, limites e a decisão condicionada de continuidade estão na [validação](../specs/001-feasibility/validation.md#cobertura-estatica-da-entrada-ppu) e em [D010](decisions.md#d010--continuar-por-um-percurso-inicial-ppu-delimitado).

## Segmentos executáveis SPU não contíguos

O [patch](../patches/ps3recomp/multi-executable-spu.patch) usa a revisão `e85647a33ce5f9391788f0e3f52ab395a7fe6a89`. A geração em cópia isolada monta o código pela posição no local store, recusa saltos e continuações sem entrada gerada e identifica imagens multi-segmento pelo ELF inteiro. O caminho de segmento único conservou as fontes produzidas no inventário anterior.

Para reproduzir o ensaio sintético, exporte o candidato para um novo diretório ignorado e aplique o patch à cópia. A partir de um terminal com MSVC x64, CMake, Ninja, Clang e Poetry disponíveis, execute:

```powershell
$revision = 'e85647a33ce5f9391788f0e3f52ab395a7fe6a89'
$candidate = 'local/ps3recomp-spu-experiment'
New-Item -ItemType Directory -Path $candidate
$archive = Join-Path (Resolve-Path $candidate) 'source.tar'
git -C local/ps3recomp archive --output=$archive $revision LICENSE cmake include runtime/spu tools
tar.exe -xf $archive -C $candidate
$patch = 'patches/ps3recomp/multi-executable-spu.patch'
git apply --check "--directory=$candidate" $patch
git apply "--directory=$candidate" $patch
$env:CI = '1'
poetry run python "$candidate/tools/test_spu_program_pipeline.py" -v
```

A suíte passou em 19 testes, incluindo geração, compilação, vínculo e execução sintética do salto entre segmentos. A imagem real antes rejeitada por múltiplos segmentos gerou código e compilou para AMD64. O inventário estrito inteiro gerou 12 de 13 imagens e omitiu o registro conjunto pela imagem restante. A execução dos workloads reais permanece pendente. [Resultados e limites](../specs/002-playable-prototype/validation.md#ensaio-spu-com-múltiplos-segmentos)
