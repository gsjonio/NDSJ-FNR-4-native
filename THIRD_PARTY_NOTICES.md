# Dependências e atribuições

O código versionado contém contribuições originais. O experimento local usa ps3recomp na revisão `e85647a33ce5f9391788f0e3f52ab395a7fe6a89`, mantida em `local/ps3recomp`, com sua licença principal MIT e copyright 2026 Ned Heller / sp00nznet.

O teste executou ferramentas Python PPU e compilou os cabeçalhos `runtime/ppu` desse checkout. A licença permanece junto da cópia local. O candidato e seus componentes de terceiros estão descritos na [auditoria](docs/ps3recomp-audit.md). Qualquer distribuição futura de código ou porções substanciais sob MIT deve incluir o aviso aplicável.

O host de inicialização delimitada compila o preâmbulo/helpers PPU emitidos pelo candidato, `runtime/ppu/ppu_vmx.h` e os cabeçalhos `include/ps3emu/endian.h` e `nid.h`. Seu CMake copia a licença MIT para `ps3recomp-MIT.txt` junto dos binários locais. Esse alvo usa adaptadores C++ originais e não vincula a biblioteca completa nem codecs ou intérpretes SPU.

Os serviços nativos de lwmutex reutilizam tipos, layouts e constantes de `libs/system/sysPrxForUser.h` e `include/ps3emu/error_codes.h` da mesma revisão MIT. As transições de estado, espera FIFO e timeout usam implementação C++ original. A implementação C/C++ divergente do candidato não é vinculada nesse adaptador.

O serviço offline de NETCTL usa as constantes da mesma revisão MIT em `libs/system/cellSysmodule.h`, `libs/network/cellNetCtl.h` e `include/ps3emu/error_codes.h`. O ciclo de vida do módulo e a consulta de estado usam implementação C++ original.

O [patch experimental de SPU multi-segmento](patches/ps3recomp/multi-executable-spu.patch) modifica ferramentas e testes Python do mesmo checkout MIT. Use-o com a licença do candidato que acompanha a revisão auditada.

O ambiente local de desenvolvimento usa CPython 3.13.17 x64, pacote NuGet `python`, com licença PSF e avisos em `local/toolchains/python.3.13.17/tools/LICENSE.txt`. Poetry 2.2.1, licença MIT, fica em ambiente próprio sob `local/poetry-env/`. Origem e preparação estão no [ambiente de desenvolvimento](docs/development-environment.md). Os arquivos das distribuições e suas dependências ficam nas pastas locais.

O build local do runtime usa LLVM 22.1.8 x64 do [release oficial](https://github.com/llvm/llvm-project/releases/tag/llvmorg-22.1.8), sob [Apache-2.0 com exceções LLVM](https://github.com/llvm/llvm-project/blob/llvmorg-22.1.8/llvm/LICENSE.TXT). Essa ferramenta fica em `local/toolchains/llvm-22.1.8/`.

O build experimental da biblioteca inclui `third_party/at3_standalone` do checkout auditado, derivado do PPSSPP na revisão `ebc151f8f28beca7c07c9ec5d183fc6171c4a1fc`, sob LGPL-2.1-or-later. A licença e os avisos permanecem na cópia local. A biblioteca gerada fica em `local/` e não foi distribuída. A eventual distribuição exige atender à licença conforme a forma de vínculo e entrega escolhida.

Antes de integrar bibliotecas, registrar URL, commit/tag, arquivos utilizados, licença, avisos exigidos e efeitos na distribuição. Preservar a licença aplicável.

O grupo opcional Poetry `ghidra` usa a ponte GhidraMCP 2.0 e sua extensão Java na revisão `1e980252087b2479a21b9ca6d82d5829538651a7`, Apache-2.0. A ponte, o SDK MCP Python e PyGhidra são ferramentas de desenvolvimento. O ensaio usa Ghidra 12.1.4 (Apache-2.0, com licenças por componente no pacote) e Eclipse Temurin JDK 21.0.13.1+2 (GPLv2 com Classpath Exception e avisos por módulo). As distribuições e seus avisos ficam locais; o executável nativo do jogo usa seu vínculo anterior. [GhidraMCP](https://github.com/LaurieWired/GhidraMCP/tree/1e980252087b2479a21b9ca6d82d5829538651a7) · [Ghidra](https://github.com/NationalSecurityAgency/ghidra/releases/tag/Ghidra_12.1.4_build) · [Temurin](https://github.com/adoptium/temurin21-binaries/releases/tag/jdk-21.0.13.1%2B2)

A licença MIT cobre apenas contribuições originais deste scaffold. Fight Night Round 4, sua marca, código e assets pertencem aos respectivos titulares. Não há afiliação com EA ou Sony.
