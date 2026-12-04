# Decisões arquiteturais

## D001 — PS3, Windows x64, execução nativa

Data: 2026-12-03. Estado: adotada para o início.
Origem PS3 confirmada pelo usuário; Windows x64 é o alvo inicial assumido com base no ambiente atual.
Não trocar plataforma de origem sem decisão explícita. Camadas nativas de compatibilidade são aceitáveis; emulador como produto e interpretação/JIT de CPU convidada não atendem ao objetivo.

## D002 — escopo mínimo de jogo

Data: 2026-12-03. Estado: adotada.
O usuário pediu um port simples após apontar PORTHEON. MVP: uma luta de exibição offline contra CPU, com menus originais e um controle. Excluir launcher e recursos acessórios.
Consequência: reduz escopo do produto, mas não elimina dificuldades de PPU, SPU e RSX.

## D003 — avaliar ps3recomp antes de integrar

Data: 2026-12-03. Estado: proposta de experimento.
Não há compromisso com a biblioteca. Requer revisão fixa, licença, teste sintético e análise da cópia.
Divergências na documentação impedem assumir suporte apenas pelo README.

## D004 — SDD em Markdown

Data: 2026-12-03. Estado: adotada.
Constituição e quatro arquivos por incremento, mais registro de decisões.
Sem CLI, frameworks de processo ou geração de documentos desnecessários. Spec Kit é referência de método, não dependência instalada.

## D005 — repositório público sem dados do jogo

Data: 2026-12-03. Estado: adotada.
Publicar apenas contribuições originais, documentação e metadados revisados. Dados originais, traduções automáticas do jogo e dumps ficam locais.
MIT para contribuições originais do scaffold; dependências futuras retêm suas licenças e exigem avaliação antes da incorporação.

## D006 — revisão fixa para ensaio PPU

Data: 2026-12-03. Estado: adotada para o experimento.
Fixar ps3recomp em `e85647a33ce5f9391788f0e3f52ab395a7fe6a89`. O conjunto PPU passou após compilação e execução no Windows x64. Manter o checkout sob `local/` e avaliar a integração após identificar as dependências reais do jogo.

A auditoria localizou interpretação SPU em `spu_channels.c`, inclusive um desvio independente de `SPU_INTERP_UNLIFTED`. A escolha do runtime requer demonstrar execução antecipada ou substituições equivalentes para os percursos usados pelo FNR4. Evidências e licenças na [auditoria](ps3recomp-audit.md).

## D007 — linguagens das ferramentas e do port

Em 03/12/2026, decisão adotada para a rota de recompilação investigada.

| Trabalho | Linguagem escolhida | Motivo |
| --- | --- | --- |
| Inventário de disco e relatórios | Python | Biblioteca padrão oferece parsing binário, JSON, hashes e subprocessos já verificados |
| Análise e tradução antecipada | Python nas ferramentas do candidato | Reaproveita o loader, o banco de NIDs e os tradutores PPU/SPU da revisão auditada |
| Código recompilado e serviços do jogo | C/C++ | Compatibilidade com o runtime e execução nativa x64 demonstrada no ensaio |

O código local do candidato declara C17 e C++20 em `CMakeLists.txt` e no template por jogo. Seus componentes PPU incluem fontes `.cpp`, e o ensaio real compila um driver C++ com o corpo traduzido. A integração deverá preservar essas interfaces. A auditoria aponta os requisitos adicionais de compilador para o runtime completo.

O inventário e o oráculo são executados durante o desenvolvimento. O executável x64 gerado executa o corpo compilado da função. Essa evidência orienta a escolha de C/C++ para o jogo e Python para as ferramentas. Migrar os scripts existentes para C acrescentaria uma nova implementação de parsing e automação para validar. Manter Python aproveita as ferramentas verificadas e concentra o trabalho nos percursos de execução do jogo.

A escolha de linguagens orienta a investigação. A arquitetura completa, a cobertura de SPU e gráficos e o desempenho do jogo dependem dos próximos experimentos.

## D008 — venv externa gerenciada por Poetry

Em 03/12/2026, decisão adotada a pedido do usuário, substituindo a localização da venv definida em T013.

Configurar `virtualenvs.in-project = false` e manter a venv dedicada no cache externo do Poetry. O ambiente externo foi preparado com CPython 3.13.17 e validado antes de remover a pasta `.venv` do checkout. O ambiente do próprio Poetry permanece em `local/poetry-env/`. Preparação e dependências estão no [guia de ambiente](development-environment.md).

## D009 — C/C++ como padrão do port e Python para automações necessárias

Em 03/12/2026, orientação adotada por solicitação do usuário, refinando D007.

Usar C/C++ para os componentes do port, incluindo lógica recompilada, runtime, memória, PPU/SPU, gráficos, áudio e entrada, respeitando as interfaces e os padrões do candidato avaliado.

Usar Python quando a tarefa exigir automação de desenvolvimento, como extração, uso de ferramentas de análise existentes, geração de código, compilação e testes. As ferramentas verificadas servem de base para esses procedimentos.

A prioridade de desempenho será verificada com medições reproduzíveis de CPU, GPU, memória e tempo de frame conforme os percursos do jogo estiverem disponíveis. A escolha de linguagem acompanha o controle necessário sobre esses componentes. Os critérios de fidelidade da constituição continuam orientando a implementação e as otimizações.

<a id="d010--continuar-por-um-percurso-inicial-ppu-delimitado"></a>

## D010 — continuar por um percurso inicial PPU delimitado

Em 03/12/2026, continuidade adotada com condições após T019–T021.

O runtime candidato compilou e passou por 11 testes nativos sintéticos. Onze imagens SPU compilaram para objetos AMD64, enquanto duas foram rejeitadas pelo pipeline automático. A análise inicial PPU identificou serviços e limites que precisam de observação. Evidências e matriz de lacunas estão na [validação](../specs/001-feasibility/validation.md#lacunas-e-continuidade-apos-t019t021).

Manter o candidato em avaliação. O próximo passo é especificar um harness C/C++ que execute somente o percurso PPU inicial traduzido, com memória e ABI conferidos, trace, timeout e parada explícita no primeiro limite sem suporte. Conferir registros e comportamento dos serviços realmente alcançados. Não mascarar a ausência de handler devolvendo sucesso nem usar interpretação para ultrapassar lacunas.

A integração final exige resolver os percursos SPU necessários ao MVP e demonstrar execução nativa. Renderização, áudio e desempenho do jogo permanecem sem validação. Essa decisão autoriza a investigação delimitada e mantém T009 aberta.

## D011 — host delimitado com serviços e coerência verificáveis

Em 04/12/2026, implementar o host original em C++20 com CMake/Ninja, compilando somente os helpers/interfaces auditados necessários e os intervalos PPU gerados localmente. A biblioteca completa do candidato permanece fora do vínculo porque contém caminhos de interpretação SPU e serviços com comportamentos divergentes ou sucesso sem efeitos. A revisão externa continua fixa e sem alterações nas fontes adotadas.

Ampliar o conjunto antes do build a partir de destinos realmente observados, exigindo identidade ELF e parada controlada. Cada serviço deve fornecer efeitos concretos e erros verificáveis. A memória de usuário usa inicialmente 213 MiB como política explícita de compatibilidade do candidato, com páginas host reais e contabilização; não é uma medição do orçamento original deste jogo.

Serializar acessos PPU para assegurar reserva, invalidação por escrita e ausência de perdas nos testes concorrentes. Essa escolha simplifica o diagnóstico inicial e tem custo potencial de desempenho ainda não medido. SPU/DMA e threads convidados só poderão executar após integração à coerência. Antes de otimizar, medir o percurso funcional e preservar testes de reserva/ABA, endianness e contexto. Evidências no [incremento ativo](../specs/002-playable-prototype/validation.md).
