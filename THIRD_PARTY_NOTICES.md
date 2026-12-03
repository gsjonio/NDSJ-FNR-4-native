# Dependências e atribuições

O código versionado contém contribuições originais. O experimento local usa ps3recomp na revisão `e85647a33ce5f9391788f0e3f52ab395a7fe6a89`, mantida em `local/ps3recomp`, com sua licença principal MIT e copyright 2026 Ned Heller / sp00nznet.

O teste executou ferramentas Python PPU e compilou os cabeçalhos `runtime/ppu` desse checkout. A licença permanece junto da cópia local. O candidato e seus componentes de terceiros estão descritos na [auditoria](docs/ps3recomp-audit.md). Qualquer distribuição futura de código ou porções substanciais sob MIT deve incluir o aviso aplicável.

O ambiente local de desenvolvimento usa CPython 3.13.17 x64, pacote NuGet `python`, com licença PSF e avisos em `local/toolchains/python.3.13.17/tools/LICENSE.txt`. Poetry 2.2.1, licença MIT, fica em ambiente próprio sob `local/poetry-env/`. Origem e preparação estão no [ambiente de desenvolvimento](docs/development-environment.md). Os arquivos das distribuições e suas dependências ficam nas pastas locais.

Antes de integrar bibliotecas, registrar URL, commit/tag, arquivos utilizados, licença, avisos exigidos e efeitos na distribuição. Preservar a licença aplicável.

A licença MIT cobre apenas contribuições originais deste scaffold. Fight Night Round 4, sua marca, código e assets pertencem aos respectivos titulares. Não há afiliação com EA ou Sony.
