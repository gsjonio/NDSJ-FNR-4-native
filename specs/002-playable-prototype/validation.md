# Evidências do protótipo

## Estado atual — 04/12/2026

20%, P01–P04 concluídas. Os dois presets passaram nos treze testes CTest e na validação dos dados reais; 25 testes Python passaram. A venv permanece no cache externo. O prefixo real chegou a 85 intervalos antecipadamente compilados, com TLS, criação/aquisição/liberação de mutexes, ID de thread, consulta/alocação de memória, relógio e reserva atômica. A parada atual é `cellSysmoduleLoadModule`, solicitando NETCTL. Nenhum boot completo, menu, frame, áudio ou luta validado. As seções seguintes preservam a evolução cronológica e seus limites.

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

## Pipeline integrado e primeira entrada real

Em 04/12/2026, P03 foi concluída. `tools/build_port.py` verifica revisão/fontes do candidato e toolchain, gera dois intervalos PPU delimitados, configura/compila o host, exige os oito testes CTest no JUnit, confere máquina PE x64 e valida os dados reais. A preparação produziu 73 arquivos com hashes. `diagnostic` e `release` foram compilados e validados; logs em `local/build/`.

O gerador reutiliza loader, disassembler e lifter da revisão fixa. OPD fornece limites superiores para os intervalos, sem provar que contêm somente uma função lógica. Chamadas externas ganham parada explícita ou encaminhamento de import; instruções sem suporte viram parada, e continuações silenciosamente ausentes são rejeitadas. Fontes, descritores, endereços, manifesto e hash da identidade ficam em `local/generated/startup/`.

O host original reserva memória convidada, carrega segmentos e zera BSS, prepara stack/TLS e verifica o SHA-256 do ELF contra a identidade da geração. Reutiliza helpers de endianness/PPU do candidato. O alvo delimitado não vincula biblioteca completa, interpretador SPU ou decoder de instruções em tempo de execução. Serviço, instrução, destino ou memória sem suporte encerra com código 2. Watchdog limita a execução a 15 segundos; a automação externa tem timeout de 20 segundos.

`poetry run python tools/trace_startup.py` executou a entrada real e a primeira rotina chamada, depois parou no import `sys_initialize_tls`, com saída 2. Registrou ID de thread 1, endereço do template TLS, oito bytes inicializados, 513 bytes de memória, stack e TOC. Demonstra um prefixo real antecipadamente compilado em x64. Não comprova boot, funcionamento do serviço TLS, ABI completa, menu ou luta. O contexto argc/argv ainda precisa ser implementado antes de ultrapassar essa chamada.

Os oito testes CTest conferem ELF/SFO/TLS, CLI e cinco paradas de diagnóstico em subprocessos. As paradas exigem código 2 e motivo exato, evitando aceitar crash como falha esperada. A suíte Python passou com 23 testes. Dois avisos nos helpers gerados de multiplicação ficaram no log; o código original compila com `/W4 /WX`.

Progresso de 15%, três critérios concluídos. P04–P06 permanecem abertos. Próxima dependência é validar o contexto completo de entrada e implementar o primeiro serviço efetivamente alcançado.

## Contexto de processo e serviço TLS

Em 04/12/2026, após `9364153`, loader/memória e preparação do contexto foram separados em componentes C++ testáveis. A memória confere os bytes inicializados contra o ELF, zero-fill de BSS/TLS e limites dos mapeamentos antes do dispatch. argc=1 e argv/envp big-endian ficam acima do frame de entrada, dentro da stack alinhada, com caminho original do disco e terminadores nulos.

`sys_initialize_tls` é resolvido pelo helper NID da revisão auditada. Exige correspondência entre argumentos, ID da thread e template do ELF; copia dados, limpa a cauda e confere o resultado antes de ajustar r13/retorno. A ponte de import preserva o slot TOC da ABI. Outros serviços continuam parando explicitamente.

Nove testes CTest passaram. O novo teste usa template sintético não nulo, corrompe BSS para conferir a detecção, rejeita acessos fora dos limites e valida argv por leitura big-endian independente do writer. Confere a reconstrução do TLS sobre dados antigos, compara o contexto inteiro com alterações somente em r3/r13 e rejeita thread, endereço, tamanhos ou template ausente.

O trace real confirmou a carga/argumentos, executou a entrada e retornou de TLS. O código original percorreu a conversão de argv e avançou até um destino ainda não recompilado, encerrando com código 2. Stack, TOC e argumentos foram preservados no trace privado. A evidência cobre o contexto do prefixo de entrada; ABI de outras chamadas, threads e o restante do boot permanecem sem validação.

P04 concluída e progresso de 20%, quatro critérios. P05 exige os demais serviços realmente necessários ao boot e permanece aberta. O próximo bloqueio é o destino observado no trace, a ser inspecionado antes de ampliar a tradução.

## Ampliação antecipada por destinos observados

Após `8ccccc6`, o trace passou a registrar identidade ELF, motivo da parada e destino ausente. O gerador aceita expansão somente para parada controlada compatível, rejeita repetição de destino já traduzido, confere limites executáveis e conserva os destinos no manifesto local. Limites de 128 intervalos e 64 KiB por intervalo, com continuidade explícita. Não há geração durante a execução do jogo.

Os testes Python passaram com 25 casos, incluindo trace de outro ELF, retorno incorreto, motivo incompatível, target inválido/repetido, alinhamento, fronteiras de segmento e limite de tamanho. Cada ampliação foi seguida pelo build, pelos nove testes CTest e pela validação dos dados reais.

O conjunto cresceu de dois para cinco intervalos a partir de três destinos observados. O trace atravessou um thunk com troca de TOC e duas rotinas adicionais, depois parou no import `sys_lwmutex_create`, identificado pelo banco NID auditado. Histórico de traces/resultados preservado em `local/startup-trace/history/`. O loop limitado foi encerrado nesse serviço, sem devolver sucesso fictício.

Progresso permanece em 20%. Alcançar mais chamadas não fecha P05. A inspeção inicial do candidato encontrou dois modelos de lwmutex com diferenças de representação, timeout e semântica; selecionar e validar o comportamento necessário antes de integrar a criação/sincronização. O cabeçalho público de mutex do [PSL1GHT](https://github.com/ps3dev/PSL1GHT/blob/master/ppu/include/sys/mutex.h) foi consultado como referência adicional de atributos, sem incorporar código.

## Criação de mutex alcançada no CRT

Após `023b2c4`, `sys_lwmutex_create` passou a alocar um objeto `std::recursive_timed_mutex` no registro do host e inicializar a estrutura convidada com atributos e ID de fila em big-endian. Reutiliza layouts/constantes dos cabeçalhos MIT auditados. A [interface pública de lwmutex do PSL1GHT](https://github.com/ps3dev/PSL1GHT/blob/master/ppu/include/lv2/mutex.h) foi conferida como referência estrutural, sem integrar código desse projeto.

O teste nativo confere os 24 bytes, memória adjacente, atributos preservados, erros para ponteiro/alinhamento/flags inválidos e criação duplicada. Duas threads host concorrentes criando o mesmo endereço produzem exatamente um sucesso e um erro de recurso ocupado. Herança de prioridade retorna serviço sem implementação. Não há evidência de lock/unlock, filas ou exclusão mútua do jogo; esses imports continuam parando até implementação própria.

O trace real retornou sucesso da criação com recurso host associado e avançou ao syscall 352. A tabela auditada identifica essa chamada como `SYS_MEMORY_GET_USER_MEMORY_SIZE`, com ponteiro de saída na stack. A chamada permanece sem suporte. Os nove testes CTest e a validação real passaram após a mudança. P05 continua aberta e o progresso permanece em 20%.

## Memória de usuário contabilizada no host

Após `0140169`, syscalls 348/349/352 compartilham um alocador C++ com páginas realmente comprometidas pelo Windows, first-fit alinhado e liberação por `MEM_DECOMMIT`. A consulta escreve total/disponível em big-endian; somente alocações concluídas reduzem o disponível. O orçamento de 213 MiB é uma política inicial de compatibilidade da revisão auditada, sem medição equivalente no FNR4 original. O domínio escolhido após TLS é rejeitado se conflitar com a imagem carregada. Contêineres/mapper continuam sem suporte.

Dez testes CTest passaram em `diagnostic` e `release`, seguidos da validação dos dados reais. O novo ensaio confere arredondamento/alinhamento de 64 KiB e 1 MiB, zero-fill, reutilização sem dados antigos, memória adjacente, erros de flags/ponteiros/tamanhos, esgotamento dos 213 MiB e alocações host concorrentes sem sobreposição. `VirtualQuery` confirmou `MEM_RESERVE` após liberação; o loader rejeita liberar imagem/stack como memória dinâmica. A consulta acompanha alocação/liberação e não altera a saída de uma alocação rejeitada. A sincronização dos metadados não comprova segurança de acessos de outras threads a spans durante liberação; os serviços de threads do jogo ainda não foram implementados.

O trace real retornou do syscall 352 e avançou até outro destino ainda não recompilado, com parada controlada 2. Esse percurso ainda não chamou alocação/liberação: sua evidência é sintética, enquanto a consulta já foi executada no prefixo real. Logs/resultados em `local/build/` e `local/startup-trace/diagnostic/`. P05 permanece aberta; progresso de 20%.

## Relógio monotônico alcançado na inicialização

Após `d0615e9`, o import `sys_time_get_system_time` usa `std::chrono::steady_clock` em microsegundos, com origem comum do host. Não há incremento por chamada ou escala artificial. Os onze testes CTest passaram em `diagnostic` e `release`; os 25 testes Python também passaram. O teste de relógio compara a duração de espera e leituras concorrentes com limites medidos diretamente por QPC, incluindo arredondamento de microsegundos e monotonicidade de 20 mil leituras.

A expansão guiada por traces chegou a 12 intervalos antecipadamente compilados e atravessou a criação de mais mutexes no CRT. O trace real retornou do serviço de tempo e parou em novo destino ainda não recompilado. As execuções históricas ficam em `local/startup-trace/history/`. Retornar de TLS, consulta e relógio é evidência do prefixo de inicialização, sem comprovar boot completo, pacing gráfico, áudio ou luta. P05 continua aberta, progresso de 20%.

## Reservas atômicas no percurso real

A expansão chegou a vinte intervalos; no último, o vínculo falhou por ausência do helper de store condicional. Após especificação `3baa999`, a ponte passou a manter reservas por contexto e serializar seus acessos. Escritas invalidam as reservas sobrepostas à linha de 128 bytes, mesmo se o valor não mudar. O gerador encaminha `lwarx/ldarx/stwcx./stdcx.` a essa ponte, conservando endereçamento com rA=0, CR0 e SO. Imports/syscalls invalidam reservas antes de seus efeitos diretos. A semântica foi conferida com as referências públicas IBM de [lwarx](https://www.ibm.com/docs/en/aix/7.2.0?topic=set-lwarx-load-word-reserve-indexed-instruction) e [operações atômicas Cell, dica 12](https://arcb.csc.ncsu.edu/~mueller/cluster/ps3/25tips.pdf). Não foi incorporado código dessas referências.

Doze testes CTest passaram em `diagnostic` e `release`. O novo teste executa as quatro instruções sintéticas geradas pelo mesmo tradutor usado no trecho real, conferindo endianness, índice/base, CR0/SO e consumo da reserva. Confere escrita do mesmo valor, ABA, escrita atravessando fronteira da linha, linha independente, substituição de reserva, alinhamento e ranges inválidos. Duas threads host incrementam o mesmo contador duas mil vezes sem perder atualização, com conflito inicial forçado por barreira.

O trace real agora atravessa o par atômico e segue até outra rotina ainda não compilada, encerrando com código 2. A abordagem serializada prioriza correção no diagnóstico; ainda não foi medida como solução de desempenho. SPU/DMA e threads convidados permanecem ausentes e deverão participar da coerência antes da execução. Progresso continua em 20%, P05/P06 abertas.

A ampliação seguinte chegou a 21 intervalos e criou outro mutex antes de parar no import identificado como `sys_lwmutex_lock` pelo inventário auditado. O build e os doze testes CTest passaram. Aquisição/liberação, recursão, timeout e destruição precisam de implementação própria; a criação existente não os substitui. Essa é a próxima dependência real, sem aumento no percentual.

## Aquisição e ciclo de vida de lwmutex

Após `799af43`, lock/trylock/unlock/destroy usam estado nativo protegido por mutex e condition variable, com ownership pelo ID convidado, contagem recursiva e fila FIFO. A espera libera a trava do registro; timeout é monotônico, em microsegundos, com zero para espera sem prazo. Os bytes big-endian são publicados somente nas transições efetivas. A estrutura é conferida contra o registro antes de cada operação; alterações externas ainda não modeladas retornam erro de estado, sem sobrescrita silenciosa. A [interface pública de lwmutex do PSL1GHT](https://github.com/ps3dev/PSL1GHT/blob/master/ppu/include/lv2/mutex.h) foi consultada para contratos de chamadas e timeout, sem copiar código.

Treze testes CTest passaram em diagnóstico e Release. O novo teste cobre owner/depth/queue big-endian, recursão, re-lock proibido, try-lock ocupado, unlock de outra thread, destruição ocupada/livre, limpeza, recriação, ponteiros e estrutura adulterada. Dois waiters adquirem em ordem FIFO; operações em outro mutex funcionam durante a espera. Um timeout remove somente seu waiter, preservando outro com prazo máximo de 64 bits. Duas threads host fazem duas mil atualizações sob exclusão mútua sem perder incremento. O teste tem timeout CTest de dez segundos para falhar em deadlocks.

Prioridade admite aquisição livre/recursiva; contenção com prioridade retorna ENOSYS e a ponte para explicitamente. Não há implementação de escalonamento por prioridade, threads convidados, transferência direta de ownership ou condvars convidados. O backend anterior de criação foi substituído por estado/condition variable para controlar essas transições. O trace real retornou sucesso de `sys_lwmutex_lock` e avançou a um destino ainda não recompilado, saída controlada 2. P05/P06 seguem abertas, progresso de 20%.

## Consulta de identidade da thread atual

A expansão chegou a 35 intervalos e retornou também de `sys_lwmutex_unlock` no percurso real. O próximo import observado foi confirmado no inventário como `sys_ppu_thread_get_id`. Após `407ed39`, o serviço escreve o ID de 64 bits do contexto ativo em big-endian, usando o helper de escrita do contexto de processo. Rejeita ID zero e saída nula, desalinhada ou não mapeada; a ponte reutiliza o retorno de status comum.

Treze testes CTest passaram nos dois presets e os 25 testes Python passaram. O ensaio de processo verifica ID sintético com os 64 bits ativos, bytes adjacentes, comparação integral do contexto, ponteiro com bits altos e saídas inválidas sem alteração dos bytes. O trace real retornou da consulta e adquiriu outro lwmutex, depois parou em novo destino sem compilação, saída 2. A evidência real permanece restrita à thread principal; criação/prioridades de threads e restantes serviços ainda não foram implementados. P05 aberta, progresso de 20%.

## Allocator real e vínculo do timebase

A expansão chegou a cinquenta intervalos compilados e o trace executou `sys_memory_allocate` (348), recebeu memória nativa e leu/escreveu o domínio retornado nas rotinas seguintes. A consulta e a alocação agora têm evidência real; a liberação continua validada somente no teste sintético. O intervalo seguinte falhou no vínculo por ausência de `ppu_timebase_now`.

Após `904ebab`, sistema em microsegundos e timebase derivam da mesma leitura monotônica em nanosegundos. Conversão a 79.800.000 Hz da revisão auditada por segundos/resto evita overflow; não há contador por chamada. O módulo completo de timers do candidato permanece fora do vínculo. Treze testes CTest passaram nos dois presets. O ensaio compara dez entradas, incluindo o máximo de 64 bits, com aritmética independente de 128 bits do clang-cl, além de conferir monotonicidade concorrente, origem comum e taxa contra QPC.

O host com 51 intervalos voltou a compilar e o trace real retornou da rotina que contém a leitura de timebase, depois parou em outro destino ainda sem compilação. O log de primeira leitura do helper não apareceu nesse percurso: o vínculo e os testes do contador foram verificados, mas sua instrução ainda não foi observada nesse ramo real. Não confundir presença de código com execução. P05/P06 seguem abertas; progresso de 20%.

## Diagnóstico adicional das rejeições SPU

Inspeção privada em `local/spu-gap-analysis.json`, sem alterar fontes externas ou executar SPU. A imagem rejeitada por múltiplos segmentos possui três PT_LOAD executáveis não vazios. `find_spu_functions.text_image` já monta esses segmentos em endereços locais, mas `spu_program_pipeline.code_ranges` exige um único segmento e a etapa posterior fatia o arquivo por offset/tamanho. Nessa imagem, o slice difere da imagem montada em 19.500 posições, incluindo lacunas; remover apenas a restrição de um segmento seria incorreto. A correção precisará conservar a montagem de segmentos e os limites executáveis.

A outra imagem não apresenta divergência entre slice e imagem montada; as vinte palavras rejeitadas continuam dentro da seção marcada executável. A inspeção de bytes e limites sugere região de dados, mas ainda não demonstra classificação segura nem cobertura dos destinos indiretos. Não foi aplicada exclusão por offset ou remoção de diagnósticos. P07 permanece aberta e ambos os resultados são diagnóstico, não geração/execução SPU concluída.

## Próxima fronteira: módulos e NETCTL

O prefixo cresceu de 21 para 85 intervalos por destinos observados, sempre com build, treze testes CTest, validação real e novo trace. Histórico privado em `local/startup-trace/history/`. A execução atravessou mais aquisições/liberações e consumo da memória alocada, depois parou em `cellSysmoduleLoadModule`. O argumento identifica NETCTL conforme `cellSysmodule.h` da revisão auditada. O import e seu nome foram cruzados com o inventário.

O build final em Release passou nos mesmos treze testes e na validação real. Seu trace confirmou a mesma chamada/argumento e parada controlada 2 observados em diagnóstico. Saída 2 permanece uma interrupção de diagnóstico, sem aceite de boot completo.

`cellSysmodule.c` do candidato mantém somente uma tabela de flags nessa chamada; isso não comprova disponibilidade dos serviços. `cellNetCtl.c` contém adaptação offline para outro jogo: após inicialização escreve desconectado, mas devolve erro de não inicializado. Não foi incorporado esse comportamento ao FNR4 nem retornado sucesso de carregamento fictício. O jogo importa oito APIs de NETCTL, incluindo init/term, estado/info, handlers e diálogo assíncrono. A próxima implementação precisa ativar um backend nativo coerente com o alvo offline, tratar a carga dos módulos e verificar os serviços necessários, preservando parada em funcionalidades ausentes.

Nenhuma fonte externa foi modificada, nenhuma conexão de rede foi iniciada e nenhum emulador foi executado. O timebase permanece testado/vinculado, sem log de primeira leitura nesse ramo real. P05/P06/P07 continuam abertas, progresso de 20%.
