# Plano de implementação

## Objetivo e ponto de retomada

Entregar uma luta de exibição offline contra a CPU no Windows x64: percorrer os menus originais com XInput, disputar a luta com áudio, apresentar o resultado e retornar ao menu. O aceite é o da [spec](spec.md), registrado pelos [critérios P01–P20](tasks.md). O progresso aceito permanece em **20%** (P01–P04); cobertura de tradução, testes sintéticos e prefixo de inicialização não equivalem a boot completo ou jogo funcional.

A [série principal](validation.md#série-sequencial-ppu-até-256-intervalos) chegou ao teto de 256 intervalos. Preservar seu manifesto, seus builds e seus traces. A próxima entrega parte do [ensaio OPD de 481 intervalos](validation.md#tabela-de-inicializadores-ppu): os dois presets atravessaram a parada da série principal e chegaram a uma chamada interna sem tradução no 73º inicializador.

## Dependências e organização

Reutilizar ferramentas e bibliotecas auditadas. Fixar manifesto de ferramentas, checkout externo e avisos. CMake recebe o diretório do candidato; saídas geradas e jogo ficam sob `local/`. Código original do host e correções pequenas têm responsabilidades explícitas. Reaproveitar formatos, módulos e helpers cujo comportamento seja verificado.

Preservar o pipeline aceito em P01–P04: preparação com 7-Zip e Python via Poetry externo, manifesto somente após extração válida, validação do diretório, SFO e ELF, testes de entradas malformadas e preflight dos dados reais. Não sobrescrever originais ou dados de outra versão. O host C++20 usa CMake/Ninja com os presets documentados; `--validate-only` não executa o jogo. Integrar componentes em partes verificadas, sem importar stubs ou opções sem necessidade.

## Próxima entrega — fronteira isolada de P05

1. Conferir ELF, revisão auditada e artefatos contra o [trace de 481 intervalos](../../local/p05-opd-experiment/hybrid-256/startup/build/diagnostic/result.json). Confirmar que o destino observado está alinhado, em bytes executáveis inicializados, e ainda não tem tradução. Arquivar trace e manifesto antes de cada ampliação.
2. Reutilizar a geração isolada e acrescentar um destino por trace controlado com código 2 e motivo `uncompiled target`. Manter a proveniência dos destinos da tabela e dos observados, sem duplicatas. Preservar limites por intervalo, watchdog e paradas explícitas. Validar cada avanço em `diagnostic` com build, CTest, verificação PE x64, preflight e trace que execute o novo destino.
3. Encerrar essa série no primeiro serviço ou instrução nova, em outro ponto útil comprovado (como a saída do laço de inicializadores), ou no teto isolado de 512 intervalos. Crash, timeout, falha de build/teste ou repetição de um destino já traduzido interrompem a ampliação para diagnóstico. Com a fronteira validada em `diagnostic`, usar a mesma geração em `release`; comparar a parada e relatar separadamente quantos alvos estáticos foram gerados e executados.
4. Registrar a fronteira e a próxima hipótese verificável. Se a nova parada exigir serviço, especificar ABI, efeitos, erros e teste antes da implementação; se exigir instrução, demonstrar operandos, efeitos e continuação. Repetir os testes e o trace real antes de retomar. No teto, conservar a última geração válida e verificar a recusa de uma ampliação adicional antes de propor nova estratégia; não elevar limites silenciosamente.

## Fila até o protótipo

O caminho crítico começa em **P05/P06**: traduzir PPU e resolver serviços de inicialização conforme o trace. A entrega aos subsistemas libera a validação integrada de **SPU (P07–P10)** e **apresentação (P11–P13)**. Esses percursos podem se intercalar se a inicialização exigir ambos. Menu, controle e áudio **(P13–P15)** sustentam o percurso de luta **(P16–P18)**; desempenho e reprodução limpa **(P19–P20)** fecham o protótipo. Investigações e ensaios isolados podem começar antes da integração, sem antecipar aceite.

| Critério | Trabalho, dependência e evidência de saída | Perfil principal |
| --- | --- | --- |
| P05 | Avançar pelo trace; implementar somente serviços de sistema/arquivos observados, com efeitos e erros verificados em teste e retorno real. Investigar `sys_prx_register_library` quando alcançado, não por previsão. | `runtime`, com ABI de `reverse_engineer` |
| P06 | Preservar PT_LOAD/BSS, OPD/TOC, stack, TLS, ABI e memória enquanto amplia a tradução. Demonstrar no trace a entrega real a gráficos/SPU, sem interpretação ou sucesso fictício. | `recompiler` |
| P07 | Consolidar a evidência da imagem SPU multi-segmento e classificar as 20 palavras pendentes antes de alterar a tradução; demonstrar código, dados, lacunas e segmentos das duas rejeições. | `recompiler`, com análise de `reverse_engineer` |
| P08 | Compilar, vincular e registrar programas SPU antecipados pela identidade verificada; incluir programas adicionais observados no manifesto e no pipeline. | `recompiler`, com build de `build_debug` |
| P09 | Implementar DMA, canais, mailboxes e sincronização SPURS necessários; testar efeitos e impedir entrada em intérprete ou microinterpretador. | `runtime` |
| P10 | Executar os workloads reais de inicialização; conferir efeitos e destinos indiretos ou overlays usados, sem confundir registro com execução. | `recompiler` e `runtime` |
| P11 | Apresentar o primeiro frame original via D3D12 a partir da submissão RSX observada, com clock conforme o percurso real. | `graphics` |
| P12 | Verificar shaders, texturas, formatos, render targets e sincronização necessários ao percurso, a partir dos comandos e recursos usados. | `graphics` |
| P13 | Repetir chegada ao menu original e verificar estabilidade e carregamento dos recursos. | `graphics`, com `qa_testing` |
| P14 | Navegar no menu com um controle XInput; verificar sticks, gatilhos, botões e reconexão. | `runtime`, com `qa_testing` |
| P15 | Identificar o caminho real de áudio e seus codecs; entregar saída WASAPI com cadência e sincronização medidas. | `runtime`, com `qa_testing` |
| P16 | Carregar o primeiro par distinto e a primeira arena na ordem original, registrar IDs apenas localmente e demonstrar início da luta com HUD. | `runtime` e `graphics` |
| P17 | Jogar os rounds contra a CPU e verificar movimento, golpes, defesa, animações e regras do jogo. | `qa_testing`, com correções do especialista da fronteira |
| P18 | Finalizar a luta, verificar resultado e retorno ao menu original. | `qa_testing` |
| P19 | Medir após aquecimento CPU, GPU, memória, frame e simulação segundo a cadência original e os limiares da spec; separar carregamentos e primeira compilação de shaders. | `qa_testing`, com `graphics` e `runtime` |
| P20 | Validar três ciclos completos e uma reconstrução em diretório limpo. Documentar execução, dependências e licenças; Python/Poetry não são necessários para jogar. | `qa_testing`, `build_debug` e `documentation` |

O orquestrador usa a skill `sdd` e os [perfis do DevKit](../../docs/devkit.md#distribuir-uma-tarefa). Delega até três especialistas no mesmo nível, com objetivo, critério, evidência indispensável e arquivos atribuídos. `architect` delimita o contrato quando a fronteira muda; `documentation` consolida evidências já verificadas. Enquanto P05 avança, é possível analisar a imagem SPU pendente em cópia separada ou auditar a integração RSX disponível, sem assumir o que o jogo ainda não executou. Em qualquer frente, manter builds/gerações concorrentes em saídas distintas e interfaces compartilhadas sob um único responsável. O orquestrador integra e confere os resultados.

## Checkpoints, retomada e distribuição

- **Antes de alterar:** ler o [estado compartilhado](../../PS3_PROJECT_STATE.md), o critério ativo e a última evidência; conferir processos, geração e logs atuais para não duplicar trabalho. Delimitar comportamento novo na spec e preservar a revisão de referência. Aplicar patches revisados apenas em cópia adequada e fixar revisão e licença antes de integrar código externo.
- **Ao validar:** conferir semântica, ABI, limites binários e caminhos de erro. Demonstrar a parada explícita de caminhos proibidos e o caminho antecipado sem interpretação. Registrar identidade, revisão, comando, preset, testes, trace, falha e limites. Diferenciar scaffold, teste sintético, percurso real parcial, boot, menu e luta.
- **Ao integrar:** atualizar [validação](validation.md), [critérios](tasks.md), [estado](../../PS3_PROJECT_STATE.md) e [roadmap](../../docs/roadmap.md) conforme a evidência. Só marcar critério ou elevar percentual após aceite observado; reabrir se a evidência for invalidada.
- **Ao parar ou retomar:** isolar falhas e preservar a última execução válida. Retomar pelo último trace confirmado e avançar automaticamente entre tarefas autorizadas, sem pedir que o usuário mande prosseguir a cada marco. Se a frente estiver bloqueada, continuar outra tarefa independente. Escalar apenas pré-requisito indispensável ou mudança de escopo, informando evidência, impacto e próxima ação viável.
- **Ao distribuir:** manter mídia, código traduzido e detalhes privados em `local/`. Aplicar DRY, SOLID e Clean Code de forma proporcional; escrever código, identificadores, comentários e exceções em inglês. Criar commits apenas a pedido; antes de publicar, revisar `git diff --cached` e `git ls-files`.

Continuam fora do escopo carreira, online, seleção ampla, launcher, suporte multijogo e outras plataformas. Emulador não é dependência do port e não deve ser executado sem autorização específica.
