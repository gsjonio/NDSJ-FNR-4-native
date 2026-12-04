# Evidências do protótipo

## Estado inicial

Em 03/12/2026, o usuário aprovou implementar o plano completo, com uma luta, dois boxeadores, uma arena e controle Xbox/XInput.

P01/P02 conferidos pelo [registro anterior](../001-feasibility/validation.md). Mídia BLUS30285 01.00 e ELF identificados; candidato fixado/licenças consultadas; ambiente externo Poetry; biblioteca C/C++ compilada com LLVM 22.1.8; 11 testes nativos sintéticos e função real isolada com 1.039 casos aprovados. Onze corpos SPU compilaram para x64; dois programas têm lacunas. Nenhum workload real SPU, boot, menu ou luta validado.

Progresso de 10%, dois critérios de cinco pontos. Os demais estão abertos. Criar documentos não acrescenta percentual.

## Máquina de referência

Consulta local de leitura confirmou Ryzen 7 9800X3D, RTX 5070, cerca de 31,1 GiB utilizáveis e 1.415 GiB livres na unidade C. Identifica a máquina disponível, sem estabelecer requisitos mínimos para jogar.

## Preparação local dos dados

Primeira parte de P03, após a especificação `b011817`. `tools/prepare_game.py` reutiliza o inventário para confirmar Title ID/APP_VER, cruza o cabeçalho ELF com o SELF e extrai somente PS3_GAME e PS3_DISC.SFB para diretório dedicado sob `local/`. Preserva os originais, rejeita paths que saem da extração e links simbólicos, copia o ELF e confere os hashes de SELF/ELF antes de publicar o manifesto.

Comando executado pelo Poetry externo com a ISO local, ELF recebido e 7-Zip já verificados. Manifesto em `local/game-blus30285/manifest.json`, saída zero. Na reutilização, cada arquivo preparado deve coincidir com o manifesto e os dois arquivos de origem. Testes sintéticos aceitam a cópia intacta e rejeitam mídia/ELF diferentes, arquivo alterado, ausente ou adicional, além de paths inseguros de archive/destino. A suíte Python completa passou com 21 testes.

O executável e o pipeline de geração ainda estão em integração. P03 permanece aberta e o progresso continua em 10%.

## Host nativo de validação

Build CMake/Ninja original, C17/C++20, clang-cl 22.1.8, presets `diagnostic` e `release`. `tools/build_port.py` reutiliza a verificação da toolchain auditada, mantém logs/resultados locais e confere os testes via JUnit e a máquina PE x64.

`fnr4.exe --game-dir local/game-blus30285/PS3_GAME --elf local/game-blus30285/PS3_GAME/USRDIR/EBOOT.elf --validate-only` validou metadados e ELF e retornou zero. A tabela possui cinco descritores PT_LOAD, dos quais três vazios; os dois não vazios coincidem com o inventário anterior. Os hashes das cópias ELF original/preparada coincidiram. O modo não executa código do jogo.

Os três testes CTest passaram, cobrindo parsing ELF/SFO, ajuda da CLI e rejeição de entradas ausentes. Os casos binários incluem truncamentos, campos incompatíveis, overflow de intervalos, segmentos sobrepostos, descritor em BSS, entrada fora de memória executável, Title ID/versão incorretos e limites de valores. Os builds usam `/W4 /WX` no código original. Logs em `local/build/<preset>/`.

A geração e o vínculo do trecho PPU permanecem necessários para encerrar P03. O executável atual rejeita execução normal com mensagem explícita de recurso indisponível.
