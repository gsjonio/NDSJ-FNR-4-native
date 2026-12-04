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
