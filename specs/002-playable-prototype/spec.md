# 002 — protótipo jogável

Plano aprovado pelo usuário em 03/12/2026. Substitui a sequência limitada de experimentos por um objetivo completo, preservando as evidências de 001.

## Produto e aceite

Um executável nativo Windows x64 permite percorrer os menus necessários, disputar uma luta de exibição completa contra a CPU, apresentar o resultado e retornar ao menu. Recorte confirmado de dois boxeadores distintos e uma arena, com controle Xbox/XInput e áudio real. Selecionar o primeiro par distinto e a primeira arena na ordenação original disponível e registrar os identificadores localmente. Preservar simulação, animações, física, inteligência artificial e regras.

Aceite em três execuções completas, sem crash, deadlock, serviço obrigatório substituído por sucesso fictício ou interpretação/JIT de PPU/SPU. Reconstruir em diretório limpo e iniciar por procedimento documentado, sem Python/Poetry necessários durante o jogo. Dados e traduções do jogo permanecem locais.

## Interfaces e comportamento inicial

Um único executável `fnr4.exe`, com `--game-dir` e `--elf` para arquivos locais. O modo `--validate-only` confere as entradas e encerra sem executar código do jogo. Erros e mensagens em inglês, saída não zero em entradas ausentes, incompatíveis ou truncadas. A preparação preserva ISO/ELF fornecidos, extrai para diretório ignorado e produz manifesto local com origem, identidade, hashes e arquivos necessários.

CMake/Ninja, C17/C++20 e clang-cl 22.1.8. Presets de diagnóstico e Release. Candidato na revisão auditada `e85647a33ce5f9391788f0e3f52ab395a7fe6a89`. Alterações externas necessárias serão patches originais versionados, com verificação de revisão e conteúdo antes da aplicação. Não alterar silenciosamente o checkout auditado.

A execução inicial é delimitada e instrumentada. Conferir carregamento PT_LOAD/BSS, stack, TLS, TOC, ABI, imports, syscalls e destinos indiretos. Interromper no primeiro serviço, instrução ou destino sem suporte. Timeout de diagnóstico distingue interrupção controlada de progresso real. Não iniciar frame clock ou subsistemas sem necessidade demonstrada.

Qualquer entrada em interpretação, inclusive microinterpretador SPU, é erro fatal no ensaio real. Código sem cobertura antecipada exige tradução ou implementação nativa equivalente verificada. Registros de handlers não comprovam ABI nem semântica.

O primeiro subconjunto gerado contém a entrada do ELF e a primeira função diretamente chamada por ela, descobertas automaticamente pelas ferramentas auditadas. Imports têm destinos explícitos. `--trace-startup` executa somente esse conjunto antecipado, com mapa de funções, segmentos e stack verificados; primeiro import, syscall ou destino ainda não implementado encerra com erro e contexto. O build de diagnóstico possui limite de execução de 15 segundos. Endereços, receitas e fontes emitidas ficam locais. A tradução deve converter instruções não suportadas em parada explícita, nunca ignorá-las silenciosamente.

Antes de avançar além de TLS, preparar argc=1, argv[0]=`/dev_bdvd/PS3_GAME/USRDIR/EBOOT.BIN`, vetores argv/envp terminados em nulo e ponteiros de 64 bits big-endian em stack alinhada a 16 bytes. Reservar o frame de entrada antes dos dados argv para que os prólogos não os sobrescrevam. Conferir conteúdo dos segmentos, zero-fill de BSS/TLS, TOC, stack e argumentos antes do dispatch.

Implementar somente `sys_initialize_tls` no primeiro avanço. Resolver o NID pelo helper auditado. Exigir que thread/template/tamanhos dos argumentos coincidam com o ELF/contexto ativo; rejeitar divergências com parada explícita. Copiar o template, zerar a cauda, ajustar r13 ao bloco TLS com viés da ABI e retornar sucesso somente após conferir os efeitos. Preservar os demais registradores. Testar padrão não nulo no template, zero-fill, reinicialização e argumentos inválidos, além do percurso real. Outros imports permanecem sem suporte até investigação específica.

Ampliar o conjunto antecipado somente a partir de um trace local com saída controlada 2, motivo `uncompiled target` e identidade ELF coincidente. A automação registra esse destino no manifesto local e mantém os destinos observados nas gerações posteriores. Rejeitar endereços fora dos segmentos executáveis, trace incompatível, destino já traduzido que continua falhando ou mais de 128 intervalos. Limitar cada intervalo a 64 KiB, ao próximo descritor OPD ou ao fim do segmento, com parada em continuação ausente. Esse mecanismo só gera código antes do build; não traduz nem interpreta instruções durante a execução do jogo.

O serviço seguinte observado é `sys_lwmutex_create`. Implementar sua criação com um objeto real de sincronização do host, registro por endereço convidado, atributos e identificador de fila em big-endian. Reutilizar os tipos/constantes da revisão auditada, sem adotar os dois modelos divergentes de lwmutex do candidato como equivalentes. Validar ponteiros, alinhamento e atributos; devolver erros específicos para argumento inválido, memória inacessível ou recriação. Conferir os 24 bytes da estrutura e preservação da memória adjacente. Serviços lock/unlock/destroy permanecem sem suporte até implementação e testes próprios; criar o recurso não comprova exclusão mútua do jogo.

O próximo syscall observado é a consulta de memória 352. Vincular consulta/alocação/liberação ao mesmo estado de memória nativa. Adotar inicialmente o orçamento de compatibilidade de 213 MiB usado pelo candidato, explicitamente sem afirmar medição desse valor no FNR4 original. Reservar o domínio contíguo a partir de `0x11000000`, após a janela TLS, e rejeitar conflitos com regiões carregadas. Syscalls 348/349/352 devem alocar páginas host de verdade, liberar/decommitir regiões, devolver ponteiros/contadores big-endian e contabilizar somente operações concluídas. Suportar páginas de 64 KiB/1 MiB, arredondamento conforme o candidato, reutilização de lacunas e erros de tamanho/flags/ponteiro/recursos. Consulta válida precisa refletir as alocações e liberações reais. Contêineres, compartilhamento e mapper permanecem sem suporte.

## Apresentação, entrada e áudio

A inicialização alcançou `sys_time_get_system_time`. Fornecer microsegundos reais a partir do relógio monotônico do host, com a mesma origem para todos os chamadores e sem avanço artificial por chamada. Preservar o contexto PPU exceto o retorno e o slot TOC já previsto para imports. Conferir monotonicidade e tempo transcorrido com uma medição QPC independente. O contador será a fonte comum para integrações futuras, mas esse serviço isolado não comprova cadência de simulação, frame ou áudio. Não incluir pausas, escala de tempo ou outro relógio virtual nesta etapa.

A ampliação seguinte exigiu `lwarx/stwcx.`. Não vincular o helper de compare-and-swap isolado como prova de reserva PowerPC. Implementar pares de 32/64 bits com reserva por contexto, consumo em toda tentativa de store condicional e invalidação por escrita na linha de 128 bytes, inclusive escritas do mesmo valor e sequência ABA. Serializar os acessos da ponte nativa, validar alinhamento/ranges e conservar CR0/SO segundo a instrução. Escritas em outras linhas não invalidam a reserva. Encaminhar loads/stores recompilados pela ponte; invalidar reservas nas fronteiras de imports/syscalls que podem modificar memória diretamente. Conferir dois contextos concorrentes, sobreposição, substituição de reserva e endianness. SPU/DMA/threads convidados continuam sem suporte e sua integração deverá participar da mesma coerência antes de executar esses percursos. A serialização inicial favorece correção diagnóstica; qualquer otimização exige medição e preservação dos testes.

Um backend D3D12 no Windows, aproveitando o candidato. Validar comandos RSX, shaders, formatos, texturas, render targets e sincronização usados. XInput para um controle e WASAPI para saída. Conferir codecs reais antes de integrar bibliotecas adicionais; fixar versão e licença antes do uso. Tratar desconexão/reconexão do controle.

## Desempenho e acompanhamento

Máquina inicial Ryzen 7 9800X3D/RTX 5070. Determinar resolução/cadência originais. Após aquecimento, p95 do tempo de frame até 1,25 vez o orçamento original, p99 até duas vezes e simulação entre 99% e 101% do tempo real. Separar carregamentos e primeira compilação de shaders. Registrar CPU/GPU/memória e percentis por execução.

Vinte critérios de cinco pontos em `tasks.md`. Estado inicial de 10%, baseado nas evidências anteriores. Informar conclusão, trabalho atual e bloqueio; nenhuma aprovação intermediária repetida. Reabrir critérios cuja evidência seja invalidada. Perguntar somente por pré-requisito indispensável ou mudança de escopo.

Carreira, online, seleção ampla, launcher, suporte multijogo e outras plataformas ficam fora do escopo. O objetivo depende da resolução verificável dos problemas de tradução e runtime, sem prometer viabilidade já demonstrada.
